###
# decomp-toolkit project generator
# Generates build.ninja and objdiff.json.
#
# This generator is intentionally project-agnostic
# and shared between multiple projects. Any configuration
# specific to a project should be added to `configure.py`.
#
# If changes are made, please submit a PR to
# https://github.com/encounter/dtk-template
###

import io
import json
import math
import os
import re
import platform
import shlex
import subprocess
import sys
from pathlib import Path
from typing import (
    IO,
    Any,
    Callable,
    Dict,
    Iterable,
    List,
    Optional,
    Set,
    Tuple,
    TypedDict,
    Union,
    cast,
)

from . import ninja_syntax
from .ninja_syntax import serialize_path

if sys.platform == "cygwin":
    sys.exit(
        f"Cygwin/MSYS2 is not supported."
        f"\nPlease use native Windows Python instead."
        f"\n(Current path: {sys.executable})"
    )

Library = Dict[str, Any]


PrecompiledHeader = Dict[str, Any]


class Object:
    def __init__(self, completed: bool, name: str, **options: Any) -> None:
        self.name = name
        self.completed = completed
        self.options: Dict[str, Any] = {
            "add_to_all": None,
            "asflags": None,
            "asm_dir": None,
            "cflags": None,
            "extab_padding": None,
            "extra_asflags": [],
            "extra_cflags": [],
            "extra_clang_flags": [],
            "lib": None,
            "static_library": None,
            # For objects pulled from a downloaded static library: the archive
            # id (lib_archive) and the member path inside it (lib_member).
            "lib_archive": None,
            "lib_member": None,
            "compiler_version": None,
            "env": None,
            # Per-unit objdiff diff options, written to the unit in objdiff.json.
            "objdiff_options": None,
            # Executable to invoke, relative to the compiler directory. Defaults
            # to cl.exe; hand-supplied compilers may keep their own name/layout.
            "compiler_exe": None,
            # MSVC 6 path map entries of this unit alone, {checkout directory: original path},
            # replacing config.cl6_map's entry for the same directory (tools/cl6_paths.py).
            "cl6_map": None,
            # MSVC precompiled header: {"header": header to precompile, "source":
            # .cpp that only includes it, "forced": optional, default True}. The PCH
            # is built once, at the source's path under the build directory, with the
            # cflags of the units naming it (not their extra_cflags), and each unit is
            # built with /Yu<header> against it, and with /FI<header> unless "forced"
            # is False: a forced header is one the unit's source does not include.
            "pch": None,
            # MSVC: directory to run cl from, passing it the source's file name alone (and every
            # other path relative to the directory), as a build that compiled from within the
            # directory did: __FILE__ is then the file name.
            "cl_dir": None,
            # Rename the compiled object's initializer labels after the target split's names
            # (tools/label-objects.py) right after cl, so symbols.txt need not follow cl's
            # numbering. None takes ProjectConfig.label_objects.
            "label_objects": None,
            "progress_category": None,
            "scratch_preset_id": None,
            "shift_jis": None,
            "source": name,
            "src_dir": None,
        }
        self.options.update(options)

        # Internal
        self.src_path: Optional[Path] = None
        self.asm_path: Optional[Path] = None
        self.src_obj_path: Optional[Path] = None
        self.asm_obj_path: Optional[Path] = None
        self.ctx_path: Optional[Path] = None

    def resolve(self, config: "ProjectConfig", lib: Library) -> "Object":
        # Use object options, then library options
        obj = Object(self.completed, self.name, **lib)
        for key, value in self.options.items():
            if value is not None or key not in obj.options:
                obj.options[key] = value

        # Use default options from config
        def set_default(key: str, value: Any) -> None:
            if obj.options[key] is None:
                obj.options[key] = value

        set_default("add_to_all", True)
        set_default("asflags", config.asflags)
        set_default("asm_dir", config.asm_dir)
        set_default("extab_padding", None)
        set_default("compiler_version", config.linker_version)
        set_default("scratch_preset_id", config.scratch_preset_id)
        set_default("shift_jis", config.shift_jis)
        set_default("src_dir", config.src_dir)

        # A static library's objects are reported under it as well.
        if lib.get("static_library"):
            category = obj.options["progress_category"]
            categories = category if isinstance(category, list) else [category] if category else []
            obj.options["progress_category"] = [*categories, lib["lib"]]

        # Validate progress categories
        def check_category(category: str):
            if not any(category == c.id for c in config.progress_categories):
                sys.exit(
                    f"Progress category '{category}' missing from config.progress_categories"
                )

        progress_category = obj.options["progress_category"]
        if isinstance(progress_category, list):
            for category in progress_category:
                check_category(category)
        elif progress_category is not None:
            check_category(progress_category)

        # Resolve paths
        build_dir = config.out_path()
        obj.src_path = Path(obj.options["src_dir"]) / obj.options["source"]
        if obj.options["asm_dir"] is not None:
            obj.asm_path = (
                Path(obj.options["asm_dir"]) / obj.options["source"]
            ).with_suffix(".s")
        base_name = Path(self.name).with_suffix("")
        obj.src_obj_path = build_dir / "src" / f"{base_name}.o"
        obj.asm_obj_path = build_dir / "mod" / f"{base_name}.o"
        obj.ctx_path = build_dir / "src" / f"{base_name}.ctx"
        return obj


class ProgressCategory:
    def __init__(self, id: str, name: str) -> None:
        self.id = id
        self.name = name


class ProjectConfig:
    def __init__(self) -> None:
        # Paths
        self.build_dir: Path = Path("build")  # Output build files
        self.src_dir: Path = Path("src")  # C/C++/asm source files
        self.tools_dir: Path = Path("tools")  # Python scripts
        self.asm_dir: Optional[Path] = Path(
            "asm"
        )  # Override incomplete objects (for modding)

        # Tooling
        self.binutils_tag: Optional[str] = None  # Git tag
        self.binutils_path: Optional[Path] = None  # If None, download
        self.dtk_tag: Optional[str] = None  # Git tag
        self.dtk_path: Optional[Path] = None  # If None, download
        self.compilers_tag: Optional[str] = None  # 1
        self.compilers_path: Optional[Path] = None  # If None, download
        # Static libraries to pull verbatim objects from. `static_libs` maps a
        # lib id (e.g. "libcmt") to the package it ships in (e.g. "msvc6.5").
        # The user supplies each lib at orig/libs/<package>/<lib_id>.lib; members
        # are extracted at build time (see LibObject). The .LIB and extracted
        # .obj are build artifacts.
        self.static_libs: Dict[str, str] = {}
        # Extra compilers downloaded alongside the main one. Maps a
        # compiler_version (e.g. "ICC/5.0.1") to the (tool, tag) pair that
        # download_tool.py fetches it with.
        self.extra_compilers: Dict[str, Tuple[str, str]] = {}
        self.wibo_tag: Optional[str] = None  # Git tag
        self.wrapper: Optional[Path] = None  # If None, download wibo on Linux
        self.sjiswrap_tag: Optional[str] = None  # Git tag
        self.sjiswrap_path: Optional[Path] = None  # If None, download
        self.ninja_path: Optional[Path] = None  # If None, use system PATH
        self.objdiff_tag: Optional[str] = None  # Git tag
        self.objdiff_path: Optional[Path] = None  # If None, download

        # Project config
        self.non_matching: bool = False
        self.build_rels: bool = True  # Build REL files
        self.check_sha_path: Optional[Path] = None  # Path to version.sha1
        self.config_path: Optional[Path] = None  # Path to config.yml
        self.generate_map: bool = False  # Generate map file(s)
        # Debug build: emit a per-object /Zi vc60 type server (.o.pdb) so the
        # openblack lld-link fork can merge VC6 types into the program PDB.
        self.debug: bool = False
        # Autogenerated units held back from the link because the linker emits
        # that region itself (e.g. the IMAGE_DEBUG_DIRECTORY under /debug).
        self.linker_provided_units: Optional[List[str]] = None
        # Units holding what the original linker left in an image rather than
        # anything a compiler produced (e.g. LHDialog's /INCREMENTAL padding), by
        # module name. The split's copy is linked as it is, and objdiff.json (so
        # the progress report) leaves them out.
        self.linker_padding_units: Dict[str, List[str]] = {}
        # Links with libraries (the link's `libraries`) whose import tables and thunks
        # lld-link makes, by module name (PE): "image", the original DLL's file name, and
        # "dlls", those of its libraries that tools/import-libs.py writes as import
        # libraries. The split's import thunks are left out of the link and objdiff.json.
        self.generated_imports: Dict[str, Dict[str, Any]] = {}
        # Other units the linker makes itself in such a link (.idata, alignment),
        # by module name, left out likewise.
        self.linker_made_units: Dict[str, List[str]] = {}
        # Linker flags for the base image only; modules link without them (PE).
        self.base_ldflags: Optional[List[str]] = None
        # Linker flags for one module DLL, by module name (PE). They follow dtk's
        # response file, whose /OPT:NOREF and /OPT:NOICF they can override; with
        # /OPT:REF the module links without its /includeglob:*, which would make
        # every symbol a GC root (dtk applies dead_strip to the base image only).
        self.module_ldflags: Dict[str, List[str]] = {}
        # Static libraries (config.static_libs ids) a link searches after its objects, by link
        # name (PE): the linker takes from each only the members something references.
        self.link_libs: Dict[str, List[str]] = {}
        # Links (the base image's name, or a module's) whose image link.exe built
        # with /OPT:ICF. Which of several identical functions it kept depends on
        # every candidate in the link, so their recompiled units are folded onto
        # the split's copies (`dtk coff fold`) instead of linked as compiled (PE).
        self.icf_links: List[str] = []
        # Per ICF link, the static (file-local) functions /OPT:ICF folded across units onto one
        # copy that the split names as a global function (`dtk coff fold --fold-static`).
        self.icf_static_folds: Dict[str, List[str]] = {}
        self.asflags: Optional[List[str]] = None  # Assembler flags
        self.ldflags: Optional[List[str]] = None  # Linker flags
        self.libs: Optional[List[Library]] = None  # List of libraries
        self.precompiled_headers: Optional[List[PrecompiledHeader]] = (
            None  # List of precompiled headers
        )
        self.linker_version: Optional[str] = None  # mwld version
        self.version: Optional[str] = None  # Version name
        self.warn_missing_config: bool = False  # Warn on missing unit configuration
        # Rename each compiled C/C++ object's initializer labels after the target split's names
        # right after cl (tools/label-objects.py). An Object's label_objects overrides it.
        self.label_objects: bool = False
        self.warn_missing_source: bool = False  # Warn on missing source file
        self.rel_strip_partial: bool = True  # Generate PLFs with -strip_partial
        self.rel_empty_file: Optional[str] = (
            None  # Object name for generating empty RELs
        )
        self.shift_jis = (
            True  # Convert source files from UTF-8 to Shift JIS automatically
        )
        self.reconfig_deps: Optional[List[Path]] = (
            None  # Additional re-configuration dependency files
        )
        self.custom_build_rules: Optional[List[Dict[str, Any]]] = (
            None  # Custom ninja build rules
        )
        self.custom_build_steps: Optional[Dict[str, List[Dict[str, Any]]]] = (
            None  # Custom build steps, types are ["pre-split", "pre-compile", "post-compile", "post-link", "post-build"]
        )
        self.generate_compile_commands: bool = (
            True  # Generate compile_commands.json for clangd
        )
        self.extra_clang_flags: List[str] = []  # Extra flags for clangd
        self.scratch_preset_id: Optional[int] = (
            None  # Default decomp.me preset ID for scratches
        )
        self.link_order_callback: Optional[Callable[[int, List[str]], List[str]]] = (
            None  # Callback to add/remove/reorder units within a module
        )
        self.context_exclude_globs: List[
            str
        ] = []  # Globs to exclude from context files
        self.context_defines: List[
            str
        ] = []  # Macros to define at the top of context files
        self.context_keep_dirs: List[
            str
        ] = []  # Directories whose headers stay as plain #include in context files

        # Progress output and report.json config
        self.progress = True  # Enable report.json generation and CLI progress output
        self.progress_modules: bool = True  # Include combined "modules" category
        self.progress_each_module: bool = (
            False  # Include individual modules, disable for large numbers of modules
        )
        # Reported names of the two built-in categories. The ids stay "dol" and
        # "modules"; only the displayed name changes, so a PE project can call
        # them e.g. "runblack" and "DLLs".
        self.progress_base_name: str = "DOL"  # Name of the base image category
        self.progress_modules_name: str = "Modules"  # Name of the combined modules category
        self.progress_categories: List[ProgressCategory] = []  # Additional categories
        self.print_progress_categories: Union[bool, List[str]] = (
            True  # Print additional progress categories in the CLI progress output
        )
        self.progress_report_args: Optional[List[str]] = (
            None  # Flags to `objdiff-cli report generate`
        )

        # Progress fancy printing
        self.progress_use_fancy: bool = False
        self.progress_code_fancy_frac: int = 0
        self.progress_code_fancy_item: str = ""
        self.progress_data_fancy_frac: int = 0
        self.progress_data_fancy_item: str = ""

        # PE/COFF target support
        self.platform: str = "dol"  # "dol" or "pe"
        self.lld_link_path: Optional[Path] = None  # Path to lld-link binary (if not in PATH)
        self.lld_link_tag: Optional[str] = None  # openblack/llvm-project release tag; if set, download lld-link
        # The original build's paths (tools/cl6_paths.py): (checkout directory, original path) pairs,
        # the most specific first. C++ units compiled by cl6_compilers get their source and include
        # directories as original paths, and the compiler opens them in the checkout.
        self.cl6_map: List[Tuple[Path, str]] = []
        self.cl6_compilers: Tuple[str, ...] = ("MSVC/6.4", "MSVC/6.5", "MSVC/7.0")

    def validate(self) -> None:
        required_attrs = [
            "build_dir",
            "src_dir",
            "tools_dir",
            "check_sha_path",
            "config_path",
            "ldflags",
            "libs",
            "version",
        ]
        if self.platform == "dol":
            required_attrs.append("linker_version")
        for attr in required_attrs:
            if getattr(self, attr) is None:
                sys.exit(f"ProjectConfig.{attr} missing")

    # Creates a map of object names to Object instances
    # Options are fully resolved from the library and object
    def objects(self) -> Dict[str, Object]:
        out = {}
        for lib in self.libs or {}:
            objects: List[Object] = lib["objects"]
            for obj in objects:
                if obj.name in out:
                    sys.exit(f"Duplicate object name {obj.name}")
                out[obj.name] = obj.resolve(self, lib)
        return out

    # A library (config.libs entry) by name.
    def library(self, name: str) -> Optional[Library]:
        return next((lib for lib in self.libs or [] if lib["lib"] == name), None)

    # The libraries a link searches after its own objects, in order (its `libraries`), or None
    # for a link of objects alone.
    def link_libraries(self, name: str) -> Optional[List[str]]:
        lib = self.library(name)
        return lib.get("libraries") if lib is not None else None

    # The link a library's objects end up in: the one that lists it among its `libraries`.
    def library_link(self, name: str) -> str:
        return next((lib["lib"] for lib in self.libs or [] if name in lib.get("libraries", [])), name)

    # The static library whose import members bring in a DLL's thunks (its `imports`), or the
    # DLL's own name for an import library the project does not describe.
    def import_library(self, dll: Optional[str]) -> Optional[str]:
        return next((lib["lib"] for lib in self.libs or [] if dll in lib.get("imports", [])), dll)

    # The units of a module that lld-link makes itself: its import thunks (see
    # generated_imports), which dtk splits one by one under their symbols, and
    # linker_made_units.
    def linker_made(self, module: "BuildConfigModule") -> Set[str]:
        name = module["name"]
        made = set(self.linker_made_units.get(name, []))
        units = {unit["name"] for unit in module["units"] if unit.get("autogenerated", False)}
        missing = made - units
        if missing:
            sys.exit(f"linker_made_units not in the build config: {sorted(missing)}")
        if name in self.generated_imports:
            symbols = (self.config_path.parent / name / "symbols.txt").read_text(encoding="utf-8")
            made |= units & set(re.findall(r"^__imp_(\S+) = ", symbols, re.M))
        return made

    # Gets the output path for build-related files.
    def out_path(self) -> Path:
        return self.build_dir / str(self.version)

    # Gets the path to the compilers directory.
    # Exits the program if neither `compilers_path` nor `compilers_tag` is provided.
    def compilers(self) -> Path:
        if self.compilers_path:
            return self.compilers_path
        elif self.compilers_tag:
            return self.build_dir / "compilers"
        else:
            sys.exit("ProjectConfig.compilers_tag missing")

    # Gets the wrapper to use for compiler commands, if set.
    def compiler_wrapper(self) -> Optional[Path]:
        wrapper = self.wrapper

        if self.use_wibo():
            wrapper = self.build_dir / "tools" / "wibo"
        if not is_windows() and wrapper is None:
            wrapper = Path("wine")

        return wrapper

    # Determines whether or not to use wibo as the compiler wrapper.
    def use_wibo(self) -> bool:
        return (
            self.wibo_tag is not None
            and (sys.platform == "linux" or sys.platform == "darwin")
            and platform.machine() in ("i386", "x86_64", "aarch64", "arm64")
            and self.wrapper is None
        )


def is_windows() -> bool:
    return os.name == "nt"


# A host path as the compiler sees it: native on Windows, the Z: drive under wibo or wine.
def cl6_windows_path(path: Path) -> str:
    full = Path(os.path.abspath(path))
    return str(full) if is_windows() else "Z:" + full.as_posix().replace("/", "\\")


# config.cl6_map as CL6_MAP's value: "checkout=original|...".
def cl6_map_value(config: "ProjectConfig", overrides: Optional[Dict[Path, str]] = None) -> str:
    return "|".join(f"{cl6_windows_path(checkout)}={original}" for checkout, original in cl6_pairs(config, overrides))


# config.cl6_map with a unit's own entries (its cl6_map option) in place of those for the same
# directories, the most specific first. A unit's entry goes ahead of an equally specific one of
# config.cl6_map: cl6_paths opens a file through the first entry whose original path matches, and
# a unit's own original can be another entry's in another case (a project's released headers in
# the same tree as the game's).
def cl6_pairs(config: "ProjectConfig", overrides: Optional[Dict[Path, str]] = None) -> List[Tuple[Path, str]]:
    pairs = list(config.cl6_map)
    if overrides:
        pairs = list(overrides.items()) + [(c, o) for c, o in pairs if c not in overrides]
        pairs.sort(key=lambda pair: -len(pair[0].parts) if pair[0] != Path(".") else 1)
    return pairs


# The original path of a checkout path (tools/cl6_paths.py), or None outside config.cl6_map.
def cl6_original(
    config: "ProjectConfig", path: Union[str, Path], overrides: Optional[Dict[Path, str]] = None
) -> Optional[str]:
    full = Path(os.path.abspath(path))
    for checkout, original in cl6_pairs(config, overrides):
        checkout = Path(os.path.abspath(checkout))
        if full == checkout or checkout in full.parents:
            rest = full.relative_to(checkout)
            return original + ("" if str(rest) == "." else "\\" + str(rest).replace("/", "\\"))
    return None


# cl flags with every /I directory replaced by its original path.
def cl6_flags(config: "ProjectConfig", flags: List[str], overrides: Optional[Dict[Path, str]] = None) -> List[str]:
    result = list(flags)
    for i, flag in enumerate(result[:-1]):
        if flag == "/I":
            result[i + 1] = cl6_original(config, result[i + 1], overrides) or result[i + 1]
    return result


# On Windows, we need this to use && in commands
CHAIN = "cmd /c " if is_windows() else ""
# Native executable extension
EXE = ".exe" if is_windows() else ""


def file_is_asm(path: Path) -> bool:
    return path.suffix.lower() == ".s"


def file_is_c(path: Path) -> bool:
    return path.suffix.lower() == ".c"


def file_is_cpp(path: Path) -> bool:
    return path.suffix.lower() in (".cc", ".cp", ".cpp", ".cxx", ".pch++")


def file_is_c_cpp(path: Path) -> bool:
    return file_is_c(path) or file_is_cpp(path)


def file_is_obj(path: Path) -> bool:
    # Prebuilt object files (e.g. extracted from a known-matching libcmt.lib)
    # that are linked verbatim rather than compiled from source.
    return path.suffix.lower() in (".obj", ".o")


def lib_member_names(archive: Path) -> Set[str]:
    # Member names of a COFF archive (.lib), as `llvm-ar p` expects them.
    data = archive.read_bytes()
    names: Set[str] = set()
    long_names = b""
    offset = 8  # "!<arch>" and newline
    while offset + 60 <= len(data):
        name = data[offset : offset + 16].rstrip()
        size = int(data[offset + 48 : offset + 58])
        offset += 60
        if name == b"//":
            long_names = data[offset : offset + size]
        elif name.startswith(b"/") and name[1:].isdigit():
            start = int(name[1:])
            names.add(long_names[start : long_names.index(b"\0", start)].decode("latin-1"))
        elif name != b"/":
            names.add(name.rstrip(b"/").decode("latin-1"))
        offset += size + (size & 1)
    return names


def lib_extracted_path(config: "ProjectConfig", obj: Object) -> Optional[Path]:
    # Path of an object extracted from a downloaded static library (LibObject),
    # preserving the archive's internal path under build/lib/<archive>/. Returns
    # None for ordinary (compiled/committed) objects.
    archive = obj.options["lib_archive"]
    member = obj.options["lib_member"]
    # None too for a member of a library the user does not have (config.static_libs).
    if archive is None or member is None or archive not in (config.static_libs or {}):
        return None
    member_path = member.replace("\\", "/").lstrip("./")
    return config.build_dir / "lib" / archive / member_path


_listdir_cache = {}


def check_path_case(path: Path):
    parts = path.parts
    if path.is_absolute():
        curr = Path(parts[0])
        start = 1
    else:
        curr = Path(".")
        start = 0

    for part in parts[start:]:
        if curr in _listdir_cache:
            entries = _listdir_cache[curr]
        else:
            try:
                entries = os.listdir(curr)
            except (FileNotFoundError, PermissionError):
                sys.exit(f"Cannot access: {curr}")
            _listdir_cache[curr] = entries

        for entry in entries:
            if entry.lower() == part.lower():
                curr = curr / entry
                break
        else:
            sys.exit(f"Cannot resolve: {path}")

    if path != curr:
        print(f"⚠️  Case mismatch: expected={path} actual={curr}")


# Flags holding a quote (a string-valued /D, such as SOURCE_DIRECTORY), whitespace or, on
# POSIX, a backslash (the original paths of tools/cl6_paths.py) are quoted for the
# command interpreter: ninja runs commands through /bin/sh on POSIX and passes them
# to CreateProcess, which cl splits by the CRT's rules, on Windows. Others pass as
# they are, so that two-part flags such as "/I include" stay two arguments.
def quote_flag(flag: str, windows: bool = os.name == "nt") -> str:
    if windows:
        return subprocess.list2cmdline([flag]) if any(c in flag for c in ' \t"') else flag
    return shlex.quote(flag) if any(c in flag for c in ' \t"\'\\') else flag


def make_flags_str(flags: Optional[List[str]], windows: bool = os.name == "nt") -> str:
    if flags is None:
        return ""
    return " ".join(quote_flag(flag, windows) for flag in flags)


# Writes dtk's link response file `src` to `dst` without the lines starting with any of
# `drop`: /includeglob:* for a module linked with /OPT:REF (see module_ldflags) or a link that
# searches libraries (link_libs, a link's `libraries`), and /ENTRY for a link that searches
# them in the original's order, whose entry point the search has to come to in its own time.
def write_filtered_rsp(src: str, dst: str, *drop: str) -> None:
    lines = Path(src).read_text(encoding="utf-8").splitlines()
    Path(dst).write_text("".join(f"{l}\n" for l in lines if not l.upper().startswith(drop)), encoding="utf-8")


def get_pch_out_name(config: ProjectConfig, pch: PrecompiledHeader) -> str:
    pch_rel_path = Path(pch["source"])
    pch_out_name = pch_rel_path.with_suffix(".mch")
    # Use absolute path as a workaround to allow this target to be matched with absolute paths in depfiles.
    #
    # Without this any object which includes the PCH would depend on the .mch filesystem entry but not the
    # corresponding Ninja task, so the MCH would not be implicitly rebuilt when the PCH is modified.
    return os.path.abspath(config.out_path() / "include" / pch_out_name)


# Unit configuration
class BuildConfigUnit(TypedDict):
    object: Optional[str]
    name: str
    autogenerated: bool


# Module configuration
class BuildConfigModule(TypedDict):
    name: str
    module_id: int
    ldscript: str
    entry: str
    units: List[BuildConfigUnit]


# Module link configuration
class BuildConfigLink(TypedDict):
    modules: List[str]


# Build configuration generated by decomp-toolkit
class BuildConfig(BuildConfigModule):
    version: str
    modules: List[BuildConfigModule]
    links: List[BuildConfigLink]


# Load decomp-toolkit generated config.json
def load_build_config(
    config: ProjectConfig, build_config_path: Path
) -> Optional[BuildConfig]:
    if not build_config_path.is_file():
        return None

    def versiontuple(v: str) -> Tuple[int, ...]:
        return tuple(map(int, (v.split("."))))

    f = open(build_config_path, "r", encoding="utf-8")
    build_config: BuildConfig = json.load(f)
    config_version = build_config.get("version")
    if config_version is None:
        print("Invalid config.json, regenerating...")
        f.close()
        os.remove(build_config_path)
        return None

    dtk_version = str(config.dtk_tag)[1:]  # Strip v
    if versiontuple(config_version) < versiontuple(dtk_version):
        print("Outdated config.json, regenerating...")
        f.close()
        os.remove(build_config_path)
        return None

    f.close()

    # Apply link order callback
    if config.link_order_callback:
        modules: List[BuildConfigModule] = [build_config, *build_config["modules"]]
        for module in modules:
            unit_names = list(map(lambda u: u["name"], module["units"]))
            unit_names = config.link_order_callback(module["module_id"], unit_names)
            units: List[BuildConfigUnit] = []
            for unit_name in unit_names:
                units.append(
                    # Find existing unit or create a new one
                    next(
                        (u for u in module["units"] if u["name"] == unit_name),
                        {"object": None, "name": unit_name, "autogenerated": False},
                    )
                )
            module["units"] = units

    return build_config


# Generate build.ninja, objdiff.json and compile_commands.json
def generate_build(config: ProjectConfig) -> None:
    config.validate()
    objects = config.objects()
    build_config = load_build_config(config, config.out_path() / "config.json")
    generate_build_ninja(config, objects, build_config)
    generate_objdiff_config(config, objects, build_config)
    generate_compile_commands(config, objects, build_config)


# Generate build.ninja
def generate_build_ninja(
    config: ProjectConfig,
    objects: Dict[str, Object],
    build_config: Optional[BuildConfig],
) -> None:
    out = io.StringIO()
    n = ninja_syntax.Writer(out)
    n.variable("ninja_required_version", "1.3")
    n.newline()

    configure_script = Path(os.path.relpath(os.path.abspath(sys.argv[0])))
    python_lib = Path(os.path.relpath(__file__))
    python_lib_dir = python_lib.parent
    n.comment("The arguments passed to configure.py, for rerunning it.")
    n.variable("configure_args", sys.argv[1:])
    n.variable("python", f'"{sys.executable}"')
    n.newline()

    ###
    # Variables
    ###
    n.comment("Variables")
    n.variable("ldflags", make_flags_str(config.ldflags))
    if config.linker_version is None:
        sys.exit("ProjectConfig.linker_version missing")
    else:
        n.variable("compiler_version", Path(config.linker_version))
    n.variable("objdiff_report_args", make_flags_str(config.progress_report_args))
    n.newline()

    ###
    # Tooling
    ###
    n.comment("Tooling")

    build_path = config.out_path()
    report_path = build_path / "report.json"
    build_tools_path = config.build_dir / "tools"
    download_tool = config.tools_dir / "download_tool.py"
    n.rule(
        name="download_tool",
        command=f"$python {download_tool} $tool $out --tag $tag",
        description="TOOL $out",
    )

    decompctx = config.tools_dir / "decompctx.py"
    n.rule(
        name="decompctx",
        command=f"$python {decompctx} $in -o $out -d $out.d $includes $excludes $defines $keeps",
        description="CTX $in",
        depfile="$out.d",
        deps="gcc",
    )

    cargo_rule_written = False

    def write_cargo_rule():
        nonlocal cargo_rule_written
        if not cargo_rule_written:
            n.pool("cargo", 1)
            n.rule(
                name="cargo",
                command="cargo build --release --manifest-path $in --bin $bin --target-dir $target",
                description="CARGO $bin",
                pool="cargo",
                depfile=Path("$target") / "release" / "$bin.d",
                deps="gcc",
                restat=1,
            )
            cargo_rule_written = True

    if config.dtk_path is not None and config.dtk_path.is_file():
        dtk = config.dtk_path
    elif config.dtk_path is not None:
        dtk = build_tools_path / "release" / f"dtk{EXE}"
        write_cargo_rule()
        n.build(
            outputs=dtk,
            rule="cargo",
            inputs=config.dtk_path / "Cargo.toml",
            implicit=config.dtk_path / "Cargo.lock",
            variables={
                "bin": "dtk",
                "target": build_tools_path,
            },
        )
    elif config.dtk_tag:
        dtk = build_tools_path / f"dtk{EXE}"
        n.build(
            outputs=dtk,
            rule="download_tool",
            implicit=download_tool,
            variables={
                "tool": "dtk",
                "tag": config.dtk_tag,
            },
        )
    else:
        sys.exit("ProjectConfig.dtk_tag missing")

    if config.objdiff_path is not None and config.objdiff_path.is_file():
        objdiff = config.objdiff_path
    elif config.objdiff_path is not None:
        objdiff = build_tools_path / "release" / f"objdiff-cli{EXE}"
        write_cargo_rule()
        n.build(
            outputs=objdiff,
            rule="cargo",
            inputs=config.objdiff_path / "Cargo.toml",
            implicit=config.objdiff_path / "Cargo.lock",
            variables={
                "bin": "objdiff-cli",
                "target": build_tools_path,
            },
        )
    elif config.objdiff_tag:
        objdiff = build_tools_path / f"objdiff-cli{EXE}"
        n.build(
            outputs=objdiff,
            rule="download_tool",
            implicit=download_tool,
            variables={
                "tool": "objdiff-cli",
                "tag": config.objdiff_tag,
            },
        )
    else:
        sys.exit("ProjectConfig.objdiff_tag missing")

    sjiswrap = None
    if config.sjiswrap_path:
        sjiswrap = config.sjiswrap_path
    elif config.sjiswrap_tag:
        sjiswrap = build_tools_path / "sjiswrap.exe"
        n.build(
            outputs=sjiswrap,
            rule="download_tool",
            implicit=download_tool,
            variables={
                "tool": "sjiswrap",
                "tag": config.sjiswrap_tag,
            },
        )

    wrapper = config.compiler_wrapper()
    if wrapper is not None and config.use_wibo():
        n.build(
            outputs=wrapper,
            rule="download_tool",
            implicit=download_tool,
            variables={
                "tool": "wibo",
                "tag": config.wibo_tag,
            },
        )

    wrapper_implicit: Optional[Path] = None
    if wrapper is not None and (wrapper.exists() or config.use_wibo()):
        wrapper_implicit = wrapper

    wrapper_cmd = f"{wrapper} " if wrapper else ""

    compilers: Optional[Path] = config.compilers()
    # download_tool.py patches MSVC 6 after downloading it (tools/cl6_paths.py): a new patch
    # downloads it again.
    cl6_patch = [config.tools_dir / "cl6_paths.py", config.tools_dir / "cl6_paths_code.json"]
    if config.cl6_map and config.compilers_path is not None:
        for version in config.cl6_compilers:
            c1xx = config.compilers_path / version / "c1xx.dll"
            if c1xx.is_file() and b".cl6\0\0\0\0" not in c1xx.read_bytes()[:0x1000]:
                sys.exit(
                    f"{c1xx.parent} is not patched for the original source paths: "
                    f"run `python {config.tools_dir / 'cl6_paths.py'} apply {c1xx.parent}`"
                )
    compilers_implicit: Optional[Path] = None
    if config.compilers_path is not None:
        # A local compilers directory: depend on it as a whole. The per-rule
        # compiler paths contain ninja variables ($compiler_version, ${cl_exe})
        # that would be escaped, not expanded, in an implicit dependency.
        compilers_implicit = config.compilers_path
    elif compilers is not None and config.compilers_tag is not None:
        if config.platform == "pe":
            # For PE, download MSVC to compilers/<linker_version>/ so cl.exe
            # ends up at build/compilers/<linker_version>/cl.exe
            msvc_dir = compilers / str(config.linker_version)
            compilers_implicit = msvc_dir
            n.build(
                outputs=msvc_dir,
                rule="download_tool",
                implicit=[download_tool, *cl6_patch],
                variables={
                    "tool": "compilers_msvc",
                    "tag": config.compilers_tag,
                },
            )
        else:
            compilers_implicit = compilers
            n.build(
                outputs=compilers,
                rule="download_tool",
                implicit=download_tool,
                variables={
                    "tool": "compilers",
                    "tag": config.compilers_tag,
                },
            )

    # Extra compilers (see `extra_compilers`): fetched the same way the main
    # compiler is, so a clean tree restores them without manual steps. A local
    # compilers directory (--compilers) is used as is, like the main compiler.
    local_compiler_dirs: List[Path] = []
    if config.extra_compilers and compilers is not None:
        for compiler_version, (tool, tag) in config.extra_compilers.items():
            dest = compilers / compiler_version
            local_compiler_dirs.append(dest)
            if config.compilers_path is not None:
                continue
            n.build(
                outputs=dest,
                rule="download_tool",
                implicit=[download_tool, *(cl6_patch if tool == "compilers_msvc" else [])],
                variables={"tool": tool, "tag": tag},
            )
        n.newline()

    binutils = None
    binutils_implicit = None
    if config.binutils_path:
        binutils = config.binutils_path
    elif config.binutils_tag:
        binutils = config.build_dir / "binutils"
        binutils_implicit = binutils
        n.build(
            outputs=binutils,
            rule="download_tool",
            implicit=download_tool,
            variables={
                "tool": "binutils",
                "tag": config.binutils_tag,
            },
        )

    lld_link: Optional[Path] = None
    lld_link_implicit: List[Optional[Path]] = []
    if config.platform == "pe":
        if config.lld_link_path:
            lld_link = config.lld_link_path
            lld_link_implicit = [config.lld_link_path]
        elif config.lld_link_tag:
            llvm_dir = build_tools_path / "llvm"
            lld_link = llvm_dir / "bin" / f"lld-link{EXE}"
            lld_link_implicit = [lld_link]
            # llvm-ar ships in the same archive; declare it an implicit output so
            # the extract_lib_obj rule (which depends on it) has a known rule.
            llvm_ar_out = llvm_dir / "bin" / f"llvm-ar{EXE}"
            n.build(
                outputs=llvm_dir,
                rule="download_tool",
                implicit=download_tool,
                implicit_outputs=[lld_link, llvm_ar_out],
                variables={
                    "tool": "llvm",
                    "tag": config.lld_link_tag,
                },
            )
        else:
            lld_link = Path("lld-link")

    n.newline()

    # Static libraries (config.static_libs) are supplied by the user, not
    # committed and not downloaded. Each is read from orig/<package>/<lib_id>.lib
    # and copied into place; verbatim members are extracted at build time (see
    # LibObject). `lib_archives` maps a lib id (LibObject's first arg) to the .LIB.
    lib_archives: Dict[str, Path] = {}
    lib_members: Dict[str, Set[str]] = {}
    llvm_ar: Optional[Path] = None
    if config.static_libs and lld_link is not None:
        # llvm-ar ships alongside lld-link in the LLVM toolchain. Members carry
        # Windows archive paths (e.g. ..\build\intel\mt_obj\util.obj); stream
        # the exact member out (llvm-ar p needs the literal name).
        llvm_ar = lld_link.parent / f"llvm-ar{EXE}"
        n.rule(
            name="extract_lib_obj",
            command=f'{CHAIN}{llvm_ar} p $in "$member" > $out',
            description="AR $out",
        )
        n.rule(
            name="copy_lib",
            command=f'$python -c "import shutil,sys;'
            f'shutil.copyfile(sys.argv[1],sys.argv[2])" $in $out',
            description="COPY $out",
        )
        for lib_id, package in config.static_libs.items():
            # The .lib always lands at build/lib/<lib_id>.lib: it is both the
            # member-extraction source and the sha-checked build artifact.
            archive = config.build_dir / "lib" / f"{lib_id}.lib"
            lib_archives[lib_id] = archive
            # "<package>:<lib>" reads another file name than the lib id
            package, _, lib_file = package.partition(":")
            lib_file = lib_file or lib_id
            # A package with a directory in it is one the user keeps elsewhere under orig
            # (the DirectX SDK's lib directory).
            directory = Path("orig") / package if "/" in package else Path("orig") / "libs" / package
            local = next((p for p in (directory / f"{lib_file}{e}" for e in (".lib", ".LIB")) if p.exists()), None)
            if local is None:
                sys.exit(
                    f"Static library {lib_file}.lib not found under {directory} "
                    f"(see docs/getting_started.md)."
                )
            lib_members[lib_id] = lib_member_names(local)
            n.build(outputs=archive, rule="copy_lib", inputs=local)
        n.newline()

    # Extract verbatim members up front, even while bootstrapping without a
    # build_config: the split reads them, and extracting them only once the unit
    # list is known would make it run a second time with newer inputs. Objects are
    # declared for every version, so skip members this version's archive lacks.
    lib_extracted_added: Set[Path] = set()
    for obj in objects.values():
        extracted = lib_extracted_path(config, obj)
        if extracted is None or extracted in lib_extracted_added:
            continue
        archive = lib_archives.get(obj.options["lib_archive"])
        if archive is None or obj.options["lib_member"] not in lib_members[obj.options["lib_archive"]]:
            continue
        lib_extracted_added.add(extracted)
        n.build(
            outputs=extracted,
            rule="extract_lib_obj",
            inputs=archive,
            implicit=[llvm_ar],
            variables={"member": obj.options["lib_member"]},
        )
    n.newline()

    ###
    # Helper rule for downloading all tools
    ###
    n.comment("Download all tools")
    n.build(
        outputs="tools",
        rule="phony",
        inputs=[x for x in [dtk, sjiswrap, wrapper, compilers, binutils, objdiff, lld_link if lld_link_implicit else None] if x is not None],
    )
    n.newline()

    ###
    # Build rules
    ###
    # MWCC/MWLD strings are only emitted by the dol path; PE skips them.
    compiler_path = compilers / "$compiler_version" if compilers is not None else Path("compilers/$compiler_version")

    # MWCC
    mwcc = compiler_path / "mwcceppc.exe"
    mwcc_cmd = f"{wrapper_cmd}{mwcc} $cflags -MMD -c $in -o $basedir"
    mwcc_implicit: List[Optional[Path]] = [compilers_implicit or mwcc, wrapper_implicit]

    # MWCC with UTF-8 to Shift JIS wrapper
    mwcc_sjis_cmd = f"{wrapper_cmd}{sjiswrap} {mwcc} $cflags -MMD -c $in -o $basedir"
    mwcc_sjis_implicit: List[Optional[Path]] = [*mwcc_implicit, sjiswrap]

    # MWCC for precompiled headers
    mwcc_pch_cmd = f"{wrapper_cmd}{mwcc} $cflags -MMD -c $in -o $basedir -precompile $basefilestem.mch"
    mwcc_pch_implicit: List[Optional[Path]] = [*mwcc_implicit]

    # MWCC for precompiled headers with UTF-8 to Shift JIS wrapper
    mwcc_pch_sjis_cmd = f"{wrapper_cmd}{sjiswrap} {mwcc} $cflags -MMD -c $in -o $basedir -precompile $basefilestem.mch"
    mwcc_pch_sjis_implicit: List[Optional[Path]] = [*mwcc_implicit, sjiswrap]

    # MWCC with extab post-processing
    mwcc_extab_cmd = (
        f'{CHAIN}{mwcc_cmd} && {dtk} extab clean --padding "$extab_padding" $out $out'
    )
    mwcc_extab_implicit: List[Optional[Path]] = [*mwcc_implicit, dtk]
    mwcc_sjis_extab_cmd = f'{CHAIN}{mwcc_sjis_cmd} && {dtk} extab clean --padding "$extab_padding" $out $out'
    mwcc_sjis_extab_implicit: List[Optional[Path]] = [*mwcc_sjis_implicit, dtk]

    # MWLD
    mwld = compiler_path / "mwldeppc.exe"
    mwld_cmd = f"{wrapper_cmd}{mwld} $ldflags -o $out @$out.rsp"
    mwld_implicit: List[Optional[Path]] = [compilers_implicit or mwld, wrapper_implicit]

    # GNU as
    if binutils is not None:
        gnu_as = binutils / f"powerpc-eabi-as{EXE}"
        gnu_as_cmd = (
            f"{CHAIN}{gnu_as} $asflags -o $out $in" + f" && {dtk} elf fixup $out $out"
        )
        gnu_as_implicit = [binutils_implicit or gnu_as, dtk]
        # As a workaround for https://github.com/encounter/dtk-template/issues/51
        # include macros.inc directly as an implicit dependency
        gnu_as_implicit.append(build_path / "include" / "macros.inc")
    else:
        gnu_as_cmd = ""
        gnu_as_implicit = []

    if os.name != "nt":
        transform_dep = config.tools_dir / "transform_dep.py"
        mwcc_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_sjis_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_pch_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_pch_sjis_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_extab_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_sjis_extab_cmd += f" && $python {transform_dep} $basefile.d $basefile.d"
        mwcc_implicit.append(transform_dep)
        mwcc_sjis_implicit.append(transform_dep)
        mwcc_pch_implicit.append(transform_dep)
        mwcc_pch_sjis_implicit.append(transform_dep)
        mwcc_extab_implicit.append(transform_dep)
        mwcc_sjis_extab_implicit.append(transform_dep)

    if config.platform == "pe":
        n.comment("Link PE (lld-link)")
        n.rule(
            name="link",
            command=f"{lld_link} @$ldscript $ldflags /OUT:$out @$out.rsp",
            description="LINK $out",
            rspfile="$out.rsp",
            # $rspflags holds the flags naming C++ symbols ($ in template manglings),
            # which neither ninja nor the shell may expand on the command line.
            rspfile_content="$in_newline $rspflags",
        )
        n.newline()
        n.comment("Import libraries and layout file from an image's import tables")
        n.rule(
            name="import_libs",
            command=f"$python tools/import-libs.py $in --symbols $symbols --splits $splits --layout $layout --llvm-ar {llvm_ar} $libs",
            description="IMPORTS $layout",
        )
        n.newline()
        n.comment("Link response file without some of dtk's flags (see write_filtered_rsp)")
        n.rule(
            name="filtered_rsp",
            command='$python -c "import sys;from tools.project import write_filtered_rsp;'
            'write_filtered_rsp(*sys.argv[1:])" $in $out $drop',
            description="RSP $out",
        )
        n.newline()
        n.comment("Archive of a link from libraries")
        compiler_path = compilers / "$compiler_version" if compilers is not None else None
        # The librarian the originals were made with. lib.exe adds to an archive that is there:
        # start from none.
        lib_exe = (compiler_path / "lib.exe") if compiler_path is not None else Path("lib.exe")
        archive_rm = (
            "(if exist $out del $out)"
            if is_windows()
            else '$python -c "import os,sys;os.path.exists(sys.argv[1]) and os.remove(sys.argv[1])" $out'
        )
        n.rule(
            name="archive",
            command=f"{CHAIN}{archive_rm} && {wrapper_cmd}{lib_exe} /nologo /ignore:4078 /out:$out @$out.rsp",
            description="LIB $out",
            rspfile="$out.rsp",
            rspfile_content="$in_newline",
        )
        n.newline()
        # CL (MSVC-compatible: MSVC cl.exe or clang-cl)
        cl = (compiler_path / "${cl_exe}") if compiler_path is not None else Path("${cl_exe}")
        cl_implicit: List[Optional[Path]] = [compilers_implicit or cl if compilers is not None else None, wrapper_implicit]
        cl_implicit += local_compiler_dirs

        cl_prefix = ""
        n.variable("cl_exe", "cl.exe")
        n.newline()
        # CL6_MAP for the patched MSVC 6 compilers (tools/cl6_paths.py); other compilers ignore it.
        cl6_env = ""
        if config.cl6_map:
            n.variable("cl6_map", cl6_map_value(config).replace("$", "$$"))
            cl6_env = 'cmd /c set "CL6_MAP=$cl6_map" && ' if is_windows() else "CL6_MAP='$cl6_map' "
        # A unit with cl_dir runs cl from that directory ($cl_chdir: wibo's -C; $cl_cd: cd on
        # Windows), and $cl_up leads from it back to the build's working directory. All three are
        # empty for every other unit.
        cl_from_dir = cl if cl.is_absolute() else f"${{cl_up}}{cl}"
        n.comment("CL build (MSVC / clang-cl)")
        n.rule(
            name="cl",
            command=f"${{env}}{cl6_env}${{cl_cd}}{cl_prefix}{wrapper_cmd}${{cl_chdir}}{cl_from_dir} /nologo $cflags /c $cl_src /Fo${{cl_up}}$out /Fd${{cl_up}}$pdb",
            description="CL $out",
        )
        n.rule(
            name="cl_label",
            command=f"${{env}}{cl6_env}${{cl_cd}}{cl_prefix}{wrapper_cmd}${{cl_chdir}}{cl_from_dir} /nologo $cflags /c $cl_src /Fo${{cl_up}}$out /Fd${{cl_up}}$pdb"
            f" && $python ${{label_up}}tools/label-objects.py ${{label_up}}$label_target ${{label_up}}$out",
            description="CL $out",
        )
        n.newline()
        n.comment("Precompiled header (MSVC /Yc)")
        n.rule(
            name="cl_pch",
            command=f"${{env}}{cl6_env}{cl_prefix}{wrapper_cmd}{cl} /nologo $cflags /Yc$pch_header /Fp$out /c $cl_src /Fo$pch_obj",
            description="PCH $out",
        )
        n.newline()
        # With /Zi, /Yu needs a PDB with the name of the one that built the PCH,
        # holding its types: each unit gets its own copy to write to.
        n.comment("Copy of a precompiled header's PDB for one unit")
        n.rule(
            name="copy_pdb",
            command=f'$python -c "import shutil,sys;shutil.copyfile(sys.argv[1],sys.argv[2])" $in $out',
            description="COPY $out",
        )
        n.newline()
        n.comment("Fold a recompiled unit's COMDATs onto the image's copies in an ICF link (see icf_links)")
        n.rule(
            name="fold",
            command=f"{dtk} coff fold $in $config --unit $unit $fold_args -o $out",
            description="FOLD $out",
        )
        n.newline()

        if gnu_as_cmd:
            n.comment("Assemble asm")
            n.rule(
                name="as",
                command=gnu_as_cmd,
                description="AS $out",
            )
            n.newline()
    else:
        lld_link_implicit = []
        cl_implicit = []

        n.comment("Link ELF file")
        n.rule(
            name="link",
            command=mwld_cmd,
            description="LINK $out",
            rspfile="$out.rsp",
            rspfile_content="$in_newline",
        )
        n.newline()

        n.comment("Generate DOL")
        n.rule(
            name="elf2dol",
            command=f"{dtk} elf2dol $in $out",
            description="DOL $out",
        )
        n.newline()

        n.comment("MWCC build")
        n.rule(
            name="mwcc",
            command=mwcc_cmd,
            description="MWCC $out",
            depfile="$basefile.d",
            deps="gcc",
        )
        n.newline()

        n.comment("MWCC build (with UTF-8 to Shift JIS wrapper)")
        n.rule(
            name="mwcc_sjis",
            command=mwcc_sjis_cmd,
            description="MWCC $out",
            depfile="$basefile.d",
            deps="gcc",
        )
        n.newline()

        n.comment("MWCC build (with extab post-processing)")
        n.rule(
            name="mwcc_extab",
            command=mwcc_extab_cmd,
            description="MWCC $out",
            depfile="$basefile.d",
            deps="gcc",
        )
        n.newline()

        n.comment("MWCC build (with UTF-8 to Shift JIS wrapper and extab post-processing)")
        n.rule(
            name="mwcc_sjis_extab",
            command=mwcc_sjis_extab_cmd,
            description="MWCC $out",
            depfile="$basefile.d",
            deps="gcc",
        )

        n.comment("Assemble asm")
        n.rule(
            name="as",
            command=gnu_as_cmd,
            description="AS $out",
            # See https://github.com/encounter/dtk-template/issues/51
            # depfile="$out.d",
            # deps="gcc",
        )
        n.newline()

        n.comment("Build precompiled header")
        n.rule(
            name="mwcc_pch",
            command=mwcc_pch_cmd,
            description="PCH $out",
            depfile="$basefile.d",
            deps="gcc",
        )
        n.newline()

        n.comment("Build precompiled header (with UTF-8 to Shift JIS wrapper)")
        n.rule(
            name="mwcc_pch_sjis",
            command=mwcc_pch_sjis_cmd,
            description="PCH $out",
            depfile="$basefile.d",
            deps="gcc",
        )
        n.newline()

    if len(config.custom_build_rules or {}) > 0:
        n.comment("Custom project build rules (pre/post-processing)")
    for rule in config.custom_build_rules or {}:
        n.rule(
            name=cast(str, rule.get("name")),
            command=cast(str, rule.get("command")),
            description=rule.get("description", None),
            depfile=rule.get("depfile", None),
            generator=rule.get("generator", False),
            pool=rule.get("pool", None),
            restat=rule.get("restat", False),
            rspfile=rule.get("rspfile", None),
            rspfile_content=rule.get("rspfile_content", None),
            deps=rule.get("deps", None),
        )
        n.newline()

    def write_custom_step(
        step: str,
        prev_step: Optional[str] = None,
        extra_inputs: Optional[List[str]] = None,
    ) -> None:
        implicit: List[Union[str, Path]] = []
        if config.custom_build_steps and step in config.custom_build_steps:
            n.comment(f"Custom build steps ({step})")
            for custom_step in config.custom_build_steps[step]:
                outputs = cast(List[Union[str, Path]], custom_step.get("outputs"))

                if isinstance(outputs, list):
                    implicit.extend(outputs)
                else:
                    implicit.append(outputs)

                n.build(
                    outputs=outputs,
                    rule=cast(str, custom_step.get("rule")),
                    inputs=custom_step.get("inputs", None),
                    implicit=custom_step.get("implicit", None),
                    order_only=custom_step.get("order_only", None),
                    variables=custom_step.get("variables", None),
                    implicit_outputs=custom_step.get("implicit_outputs", None),
                    pool=custom_step.get("pool", None),
                    dyndep=custom_step.get("dyndep", None),
                )
                n.newline()

        n.build(
            outputs=step,
            rule="phony",
            inputs=implicit,
            order_only=prev_step,
            implicit=extra_inputs,
        )

    # Add all build steps needed before we compile (e.g. processing assets)
    pch_out_names = [
        get_pch_out_name(config, pch) for pch in config.precompiled_headers or []
    ]
    write_custom_step("pre-compile", extra_inputs=pch_out_names)

    ###
    # Source files
    ###
    n.comment("Source files")

    def map_path(path: Path) -> Path:
        return path.parent / (path.name + ".MAP")

    class LinkStep:
        def __init__(self, config: BuildConfigModule) -> None:
            self.name = config["name"]
            self.module_id = config["module_id"]
            self.ldscript: Optional[Path] = Path(config["ldscript"])
            self.entry = config["entry"]
            self.inputs: List[str] = []
            # Per input: its unit, the object an archive link takes for it and its library.
            self.entries: List[Dict[str, Any]] = []

        def add(
            self,
            obj: Path,
            unit: str,
            archive_obj: Optional[Path] = None,
            lib: Optional[str] = None,
            linker_made: bool = False,
            member: bool = False,
        ) -> None:
            self.inputs.append(serialize_path(obj))
            self.entries.append(
                {
                    "unit": unit,
                    "object": serialize_path(archive_obj or obj),
                    "lib": lib,
                    "linker_made": linker_made,
                    "member": member,
                }
            )

        def output(self) -> Path:
            if config.platform == "pe":
                # The base image is an .exe; additional modules are DLLs.
                ext = "exe" if self.module_id == 0 else "dll"
                return build_path / f"{self.name}.{ext}"
            elif self.module_id == 0:
                return build_path / f"{self.name}.dol"
            else:
                return build_path / self.name / f"{self.name}.rel"

        def partial_output(self) -> Path:
            if config.platform == "pe":
                # The base image is an .exe; additional modules are DLLs.
                ext = "exe" if self.module_id == 0 else "dll"
                has_post_link = bool(config.custom_build_steps and "post-link" in config.custom_build_steps)
                stem = f"{self.name}-linked" if has_post_link else self.name
                return build_path / f"{stem}.{ext}"
            elif self.module_id == 0:
                return build_path / f"{self.name}.elf"
            else:
                return build_path / self.name / f"{self.name}.plf"

        # The inputs of a link with libraries (the link's `libraries`): its own objects, then
        # each library in the order searched. A library the project builds is archived from
        # its objects with lib.exe; one it does not is the user's file.
        def library_link_inputs(self, n: ninja_syntax.Writer) -> List[str]:
            directory = build_path / "lib" / self.name
            objects: List[str] = []
            members: Dict[str, List[str]] = {}
            # A library the user has is linked as it is. It is put together from the link's
            # objects instead where they are not all its own members: the split writes its
            # import members, one of its members is not the image's (another build of the
            # library), or the link folds its objects first (icf_links).
            whole = {
                lib
                for lib in lib_archives
                if self.name not in config.icf_links
                and not (config.library(lib) or {}).get("imports")
                and all(e["member"] for e in self.entries if e["lib"] == lib)
            }
            # lib.exe indexes a symbol several members define under the last of them it is given.
            # The split's object standing in for a member carries copies of the strings and
            # constants it uses: it goes after the library's own members, as the image shows
            # the search found them.
            for e in sorted(self.entries, key=lambda e: e["lib"] in lib_archives and not e["member"]):
                if e["linker_made"] or e["lib"] in whole:
                    continue
                if e["lib"] is None:
                    objects.append(e["object"])
                else:
                    members.setdefault(e["lib"], []).append(e["object"])
            order = config.link_libraries(self.name) or []
            unplaced = sorted(set(members) - set(order))
            if unplaced:
                sys.exit(f"{self.name} does not list {unplaced} among its libraries")
            archives: List[Path] = []
            for lib in order:
                if lib in members:
                    archives.append(directory / f"{lib}.lib")
                    n.build(outputs=archives[-1], rule="archive", inputs=members[lib], implicit=[*cl_implicit, *lld_link_implicit], order_only="post-compile")
                elif lib in lib_archives:
                    archives.append(lib_archives[lib])
                elif lib in config.generated_imports.get(self.name, {}).get("dlls", []):
                    archives.append(directory / f"{lib}.lib")
            return [*objects, *map(serialize_path, archives)]

        def write(self, n: ninja_syntax.Writer) -> None:
            n.comment(f"Link {self.name}")
            if config.platform == "pe":
                # The base image is an .exe; additional modules are DLLs.
                ext = "exe" if self.module_id == 0 else "dll"
                has_post_link = bool(config.custom_build_steps and "post-link" in config.custom_build_steps)
                stem = f"{self.name}-linked" if has_post_link else self.name
                exe_path = build_path / f"{stem}.{ext}"
                pe_ldflags = list(config.ldflags)
                if self.module_id == 0 and config.base_ldflags:
                    pe_ldflags.extend(config.base_ldflags)
                map_path: Optional[Path] = None
                if config.generate_map:
                    map_path = build_path / f"{stem}.map"
                    pe_ldflags.append(f"/MAP:{serialize_path(map_path)}")
                ldscript = self.ldscript
                if self.module_id != 0:
                    pe_ldflags.extend(config.module_ldflags.get(self.name, []))
                searches_libraries = config.link_libraries(self.name) is not None
                drop = [
                    # The original link named no entry point: the linker infers it, and the
                    # startup code comes in where the search reaches it.
                    *(["/ENTRY:"] if searches_libraries else []),
                    *(
                        ["/INCLUDEGLOB:"]
                        if searches_libraries
                        or self.name in config.link_libs
                        or (self.module_id != 0 and "/OPT:REF" in (f.upper() for f in pe_ldflags))
                        else []
                    ),
                ]
                if drop and ldscript is not None:
                    filtered = ldscript.with_name(f"{ldscript.stem}_filtered{ldscript.suffix}")
                    n.build(
                        outputs=filtered,
                        rule="filtered_rsp",
                        inputs=ldscript,
                        implicit=python_lib,
                        variables={"drop": " ".join(drop)},
                    )
                    ldscript = filtered
                import_layout: Optional[Path] = None
                imports = config.generated_imports.get(self.name)
                if imports is not None:
                    directory = build_path / "lib" / self.name
                    import_layout = directory / "imports.txt"
                    pe_ldflags.append(f"/VC6IMPORTS:{serialize_path(import_layout)}")
                    symbols, splits = (config.config_path.parent / self.name / f"{f}.txt" for f in ("symbols", "splits"))
                    libs = {dll: directory / f"{dll}.lib" for dll in imports["dlls"]}
                    n.build(
                        outputs=[import_layout, *libs.values()],
                        rule="import_libs",
                        inputs=Path("orig") / str(config.version) / imports["image"],
                        implicit=[Path("tools/import-libs.py"), symbols, splits, *lld_link_implicit],
                        variables={
                            "symbols": serialize_path(symbols),
                            "splits": serialize_path(splits),
                            "layout": serialize_path(import_layout),
                            "libs": " ".join(f"--lib {dll}={serialize_path(lib)}" for dll, lib in libs.items()),
                        },
                    )
                n.build(
                    outputs=exe_path,
                    rule="link",
                    inputs=self.library_link_inputs(n)
                    if searches_libraries
                    else [*self.inputs, *(serialize_path(lib_archives[lib]) for lib in config.link_libs.get(self.name, []))],
                    implicit=[
                        ldscript,
                        import_layout,
                        *lld_link_implicit,
                    ],
                    implicit_outputs=map_path,
                    variables={
                        "ldscript": serialize_path(ldscript),
                        "ldflags": make_flags_str([f for f in pe_ldflags if "$" not in f]),
                        "rspflags": make_flags_str([f.replace("$", "$$") for f in pe_ldflags if "$" in f]),
                    },
                    order_only="post-compile",
                )
            elif self.module_id == 0:
                elf_path = build_path / f"{self.name}.elf"
                elf_ldflags = f"$ldflags -lcf {serialize_path(self.ldscript)}"
                if config.generate_map:
                    elf_map = map_path(elf_path)
                    elf_ldflags += f" -map {serialize_path(elf_map)}"
                else:
                    elf_map = None
                n.build(
                    outputs=elf_path,
                    rule="link",
                    inputs=self.inputs,
                    implicit=[
                        self.ldscript,
                        *mwld_implicit,
                    ],
                    implicit_outputs=elf_map,
                    variables={"ldflags": elf_ldflags},
                    order_only="post-compile",
                )
            else:
                preplf_path = build_path / self.name / f"{self.name}.preplf"
                plf_path = build_path / self.name / f"{self.name}.plf"
                preplf_ldflags = "$ldflags -sdata 0 -sdata2 0 -r"
                plf_ldflags = f"$ldflags -sdata 0 -sdata2 0 -r1 -lcf {serialize_path(self.ldscript)}"
                if self.entry:
                    plf_ldflags += f" -m {self.entry}"
                    # -strip_partial is only valid with -m
                    if config.rel_strip_partial:
                        plf_ldflags += " -strip_partial"
                if config.generate_map:
                    preplf_map = map_path(preplf_path)
                    preplf_ldflags += f" -map {serialize_path(preplf_map)}"
                    plf_map = map_path(plf_path)
                    plf_ldflags += f" -map {serialize_path(plf_map)}"
                else:
                    preplf_map = None
                    plf_map = None
                n.build(
                    outputs=preplf_path,
                    rule="link",
                    inputs=self.inputs,
                    implicit=mwld_implicit,
                    implicit_outputs=preplf_map,
                    variables={"ldflags": preplf_ldflags},
                    order_only="post-compile",
                )
                n.build(
                    outputs=plf_path,
                    rule="link",
                    inputs=self.inputs,
                    implicit=[self.ldscript, preplf_path, *mwld_implicit],
                    implicit_outputs=plf_map,
                    variables={"ldflags": plf_ldflags},
                    order_only="post-compile",
                )
            n.newline()

    link_outputs: List[Path] = []
    # Target objects of the split that label steps read (implicit outputs of the split).
    label_targets: List[Path] = []
    if build_config:
        link_steps: List[LinkStep] = []
        used_compiler_versions: Set[str] = set()
        source_inputs: List[Path] = []
        source_added: Set[Path] = set()
        # Precompiled header outputs already emitted -> the flags they were built with
        shared_pchs: Dict[Path, str] = {}
        missing_source: List[str] = []
        missing_config: List[str] = []
        linker_provided_units: Set[str] = set(config.linker_provided_units or [])
        linker_padding_units: Set[Tuple[str, str]] = {
            (module, unit) for module, units in config.linker_padding_units.items() for unit in units
        }

        if config.precompiled_headers:
            for pch in config.precompiled_headers:
                src_path_rel_str = Path(pch["source"])
                src_path_rel = Path(src_path_rel_str)
                pch_out_name = src_path_rel.with_suffix(".mch")
                pch_out_abs_path = Path(get_pch_out_name(config, pch))
                # Add appropriate language flag if it doesn't exist already
                cflags = pch["cflags"]
                if not any(flag.startswith("-lang") for flag in cflags):
                    if file_is_cpp(src_path_rel):
                        cflags.insert(0, "-lang=c++")
                    else:
                        cflags.insert(0, "-lang=c")

                cflags_str = make_flags_str(cflags)
                shift_jis = pch.get("shift_jis", config.shift_jis)

                n.comment(f"Precompiled header {pch_out_name}")
                n.build(
                    outputs=pch_out_abs_path,
                    rule="mwcc_pch_sjis" if shift_jis else "mwcc_pch",
                    inputs=f"include/{src_path_rel_str}",
                    variables={
                        "compiler_version": Path(pch["compiler_version"]),
                        "cflags": cflags_str,
                        "basedir": os.path.dirname(pch_out_abs_path),
                        "basefile": pch_out_abs_path.with_suffix(""),
                        "basefilestem": pch_out_abs_path.stem,
                    },
                    implicit=mwcc_pch_sjis_implicit if shift_jis else mwcc_pch_implicit,
                )
                n.newline()

        def c_build(obj: Object, src_path: Path, target_obj: Optional[str] = None) -> Optional[Path]:
            # Avoid creating duplicate build rules
            if obj.src_obj_path is None or obj.src_obj_path in source_added:
                return obj.src_obj_path
            source_added.add(obj.src_obj_path)

            cflags = obj.options["cflags"]
            extra_cflags = obj.options["extra_cflags"]
            all_cflags = cflags + extra_cflags
            cflags_str = make_flags_str(all_cflags)
            lib_name = obj.options["lib"]

            # A C++ unit of a patched MSVC 6 is compiled from its original path (tools/cl6_paths.py).
            cl6 = (
                config.platform == "pe"
                and bool(config.cl6_map)
                and obj.options["compiler_version"] in config.cl6_compilers
                and obj.options["compiler_exe"] is None
                and file_is_cpp(src_path)
            )

            cl6_overrides = obj.options["cl6_map"] if cl6 else None

            def cl_source(path: Union[str, Path]) -> str:
                original = cl6_original(config, path, cl6_overrides) if cl6 else None
                return make_flags_str([original or serialize_path(Path(path))])

            if cl6:
                cflags = cl6_flags(config, cflags, cl6_overrides)
                all_cflags = cflags + cl6_flags(config, extra_cflags, cl6_overrides)
                cflags_str = make_flags_str(all_cflags)

            if config.platform == "pe":
                # CL (MSVC / clang-cl) build rule
                cl_variables = {
                    "compiler_version": Path(obj.options["compiler_version"]) if obj.options["compiler_version"] else "",
                    "env": obj.options["env"] or "",
                    "cl_exe": obj.options["compiler_exe"] or "cl.exe",
                }
                cl6_map_variable = {}
                if cl6_overrides:
                    cl6_map_variable["cl6_map"] = cl6_map_value(config, cl6_overrides).replace("$", "$$")
                unit_implicit = list(cl_implicit)
                unit_order_only: List[Union[str, Path]] = ["pre-compile"]
                pdb = Path(f"{obj.src_obj_path}.pdb")
                pch = obj.options["pch"]
                if pch is not None:
                    header = pch["header"]
                    pch_out = config.out_path() / Path(pch["source"]).with_suffix(".pch")
                    # A /Zi or /ZI unit needs its own copy of the PDB that built the PCH (C2858,
                    # C2859). cl writes PDB file names in lower case.
                    pch_pdb = pch_out.with_name(pch_out.stem.lower() + ".pdb") if {"/Zi", "/ZI"} & set(cflags) else None
                    pch_cflags_str = make_flags_str(cflags + ([f"/Fd{pch_pdb}"] if pch_pdb else []))
                    if pch_out in shared_pchs:
                        if shared_pchs[pch_out] != pch_cflags_str:
                            sys.exit(f"{obj.name}: precompiled header {pch_out} is shared by units with other flags")
                    else:
                        shared_pchs[pch_out] = pch_cflags_str
                        n.comment(f"{pch['source']}: precompiled header {header}")
                        n.build(
                            outputs=pch_out,
                            rule="cl_pch",
                            inputs=pch["source"],
                            implicit_outputs=[pch_out.with_suffix(".pch.o"), *([pch_pdb] if pch_pdb else [])],
                            variables={
                                **cl_variables,
                                **cl6_map_variable,
                                "cflags": pch_cflags_str,
                                "cl_src": cl_source(pch["source"]),
                                "pch_header": header,
                                "pch_obj": pch_out.with_suffix(".pch.o"),
                            },
                            implicit=cl_implicit,
                            order_only="pre-compile",
                        )
                    if pch_pdb:
                        pdb = obj.src_obj_path.with_suffix("") / pch_pdb.name
                        n.build(outputs=pdb, rule="copy_pdb", inputs=pch_pdb)
                        unit_order_only.append(pdb)
                    # extra_cflags differing from the PCH's flags override them (cl warns C4652).
                    pch_flags = [*([f"/FI{header}"] if pch.get("forced", True) else []), f"/Yu{header}", f"/Fp{pch_out}"]
                    unit_implicit.append(pch_out)
                    cflags_str = make_flags_str(all_cflags + pch_flags)
                n.comment(f"{obj.name}: {lib_name} (linked {obj.completed})")
                unit_variables = {
                    **cl_variables,
                    **cl6_map_variable,
                    "cflags": cflags_str,
                    "cl_src": cl_source(src_path),
                    "pdb": pdb,
                }
                cl_dir = obj.options["cl_dir"]
                if cl_dir is not None:
                    if pch is not None:
                        sys.exit(f"{obj.name}: cl_dir does not support a precompiled header")
                    cl_dir = serialize_path(Path(cl_dir))
                    if wrapper is not None and wrapper.name == "wibo":
                        unit_variables["cl_chdir"] = f"-C {cl_dir} "
                    elif is_windows() and wrapper is None:
                        unit_variables["cl_cd"] = f"{'' if config.cl6_map else CHAIN}cd /d {cl_dir} && "
                    else:
                        sys.exit(f"{obj.name}: cl_dir needs wibo, or cl run natively on Windows")
                    unit_variables["cl_up"] = os.path.join(os.path.relpath(".", cl_dir), "")
                    dir_cflags = list(all_cflags)
                    for i, flag in enumerate(dir_cflags[:-1]):
                        # An original path (cl6) stays as it is.
                        original = re.match(r"[A-Za-z]:\\", dir_cflags[i + 1])
                        if flag == "/I" and not original and not Path(dir_cflags[i + 1]).is_absolute():
                            dir_cflags[i + 1] = os.path.relpath(dir_cflags[i + 1], cl_dir)
                    unit_variables["cflags"] = make_flags_str(dir_cflags)
                    unit_variables["cl_src"] = make_flags_str([Path(src_path).name])
                cl_rule = "cl"
                label_objects = obj.options["label_objects"]
                if label_objects is None:
                    label_objects = config.label_objects
                if label_objects and target_obj is not None:
                    cl_rule = "cl_label"
                    label_target = Path(target_obj)
                    unit_variables["label_target"] = serialize_path(label_target)
                    # cl run in cl_dir through cd /d leaves the label step there too.
                    if unit_variables.get("cl_cd"):
                        unit_variables["label_up"] = unit_variables["cl_up"]
                    unit_implicit = [
                        *unit_implicit,
                        label_target,
                        "tools/label-objects.py",
                        "tools/relabel-initializers.py",
                    ]
                    label_targets.append(label_target)
                n.build(
                    outputs=obj.src_obj_path,
                    rule=cl_rule,
                    inputs=src_path,
                    variables=unit_variables,
                    implicit=unit_implicit,
                    order_only=unit_order_only,
                )
                used_compiler_versions.add(obj.options["compiler_version"])
            else:
                # Add appropriate language flag if it doesn't exist already
                # Added directly to the source so it flows to other generation tasks
                if not any(flag.startswith("-lang") for flag in cflags) and not any(
                    flag.startswith("-lang") for flag in extra_cflags
                ):
                    # Ensure extra_cflags is a unique instance,
                    # and insert into there to avoid modifying shared sets of flags
                    extra_cflags = obj.options["extra_cflags"] = list(extra_cflags)
                    if file_is_cpp(src_path):
                        extra_cflags.insert(0, "-lang=c++")
                    else:
                        extra_cflags.insert(0, "-lang=c")

                all_cflags = cflags + extra_cflags
                cflags_str = make_flags_str(all_cflags)
                used_compiler_versions.add(obj.options["compiler_version"])

                # Add MWCC build rule
                build_rule = "mwcc"
                build_implcit = mwcc_implicit
                variables = {
                    "compiler_version": Path(obj.options["compiler_version"]),
                    "cflags": cflags_str,
                    "basedir": os.path.dirname(obj.src_obj_path),
                    "basefile": obj.src_obj_path.with_suffix(""),
                }

                if obj.options["shift_jis"] and obj.options["extab_padding"] is not None:
                    build_rule = "mwcc_sjis_extab"
                    build_implcit = mwcc_sjis_extab_implicit
                    variables["extab_padding"] = "".join(
                        f"{i:02x}" for i in obj.options["extab_padding"]
                    )
                elif obj.options["shift_jis"]:
                    build_rule = "mwcc_sjis"
                    build_implcit = mwcc_sjis_implicit
                elif obj.options["extab_padding"] is not None:
                    build_rule = "mwcc_extab"
                    build_implcit = mwcc_extab_implicit
                    variables["extab_padding"] = "".join(
                        f"{i:02x}" for i in obj.options["extab_padding"]
                    )
                n.comment(f"{obj.name}: {lib_name} (linked {obj.completed})")
                n.build(
                    outputs=obj.src_obj_path,
                    rule=build_rule,
                    inputs=src_path,
                    variables=variables,
                    implicit=build_implcit,
                    order_only="pre-compile",
                )

            # Add ctx build rule
            if obj.ctx_path is not None:
                include_dirs = []
                flags_iter = iter(all_cflags)
                for flag in flags_iter:
                    if flag in ("-I", "-i", "/I", "/i"):
                        # Two-element form: flag then path
                        try:
                            include_dirs.append(next(flags_iter))
                        except StopIteration:
                            pass
                    elif (
                        flag.startswith("-i ")
                        or flag.startswith("-I ")
                        or flag.startswith("-I+")
                        or flag.startswith("/I ")
                        or flag.startswith("/i ")
                    ):
                        include_dirs.append(flag[3:])
                includes = " ".join([f"-I {d}" for d in include_dirs])
                excludes = " ".join([f"-x {d}" for d in config.context_exclude_globs])
                defines = " ".join([f"-D {d}" for d in config.context_defines])
                keeps = " ".join([f"-k {d}" for d in config.context_keep_dirs])

                n.build(
                    outputs=obj.ctx_path,
                    rule="decompctx",
                    inputs=src_path,
                    implicit=decompctx,
                    variables={
                        "includes": includes,
                        "excludes": excludes,
                        "defines": defines,
                        "keeps": keeps,
                    },
                )
            n.newline()

            if obj.options["add_to_all"]:
                source_inputs.append(obj.src_obj_path)

            return obj.src_obj_path

        def asm_build(
            obj: Object, src_path: Path, obj_path: Optional[Path]
        ) -> Optional[Path]:
            if obj.options["asflags"] is None:
                sys.exit("ProjectConfig.asflags missing")
            asflags_str = make_flags_str(obj.options["asflags"])
            if len(obj.options["extra_asflags"]) > 0:
                extra_asflags_str = make_flags_str(obj.options["extra_asflags"])
                asflags_str += " " + extra_asflags_str

            # Avoid creating duplicate build rules
            if obj_path is None or obj_path in source_added:
                return obj_path
            source_added.add(obj_path)

            # Add assembler build rule
            lib_name = obj.options["lib"]
            n.comment(f"{obj.name}: {lib_name} (linked {obj.completed})")
            n.build(
                outputs=obj_path,
                rule="as",
                inputs=src_path,
                variables={"asflags": asflags_str},
                implicit=gnu_as_implicit,
                order_only="pre-compile",
            )
            n.newline()

            if obj.options["add_to_all"]:
                source_inputs.append(obj_path)

            return obj_path

        def add_unit(build_obj: BuildConfigUnit, link_step: LinkStep):
            obj_path, obj_name = build_obj["object"], build_obj["name"]
            if obj_name in linker_provided_units:
                linker_provided_units.remove(obj_name)
                return
            if (link_step.name, obj_name) in linker_padding_units:
                linker_padding_units.remove((link_step.name, obj_name))
                link_step.add(Path(obj_path), unit=obj_name)
                return
            obj = objects.get(obj_name)
            if obj is None:
                if not build_obj["autogenerated"]:
                    missing_config.append(f"  {obj_name}")
                if obj_path is not None:
                    # dtk marks what it wrote for bytes the linker makes itself when it searches
                    # libraries (alignment padding, the COMMON symbols): such a link leaves it out.
                    link_step.add(
                        Path(obj_path),
                        unit=obj_name,
                        lib=config.import_library(build_obj.get("import_library")),
                        linker_made=build_obj.get("linker_made", False),
                    )
                return

            if obj.options["lib_member"] is None and obj.src_path is not None and not obj.src_path.exists():
                missing_source.append(f"  {obj.src_path}")

            link_built_obj = obj.completed
            built_obj_path: Optional[Path] = None
            lib_member = obj.options["lib_member"]
            if lib_member is not None:
                # Object pulled verbatim from a downloaded static library: extract
                # the exact archive member, no compile step. The output preserves
                # the member's archive path under build/lib/<archive>/.
                archive_id = obj.options["lib_archive"]
                archive = lib_archives.get(archive_id)
                if archive is None and obj.completed:
                    sys.exit(
                        f"Object {obj.name}: unknown lib_archive '{archive_id}' "
                        f"(known: {sorted(lib_archives)})"
                    )
                if archive is None:
                    # A member of a library the user does not have: the split's object stands in.
                    link_built_obj = False
                else:
                    extracted = lib_extracted_path(config, obj)
                    if obj.options["add_to_all"]:
                        source_inputs.append(extracted)
                    built_obj_path = extracted
            elif obj.src_path is not None and obj.src_path.exists():
                check_path_case(obj.src_path)
                if file_is_c_cpp(obj.src_path):
                    # Add C/C++ build rule
                    built_obj_path = c_build(obj, obj.src_path, obj_path)
                elif file_is_asm(obj.src_path):
                    # Add assembler build rule
                    built_obj_path = asm_build(obj, obj.src_path, obj.src_obj_path)
                elif file_is_obj(obj.src_path):
                    # Prebuilt object: link verbatim, no compile step
                    if obj.options["add_to_all"]:
                        source_inputs.append(obj.src_path)
                    built_obj_path = obj.src_path
                else:
                    sys.exit(f"Unknown source file type {obj.src_path}")
            else:
                if config.warn_missing_source or obj.completed:
                    print(f"Missing source file {obj.src_path}")
                link_built_obj = False

            # Assembly overrides
            if (
                not link_built_obj
                and obj.asm_path is not None
                and obj.asm_path.exists()
            ):
                check_path_case(obj.asm_path)
                link_built_obj = True
                built_obj_path = asm_build(obj, obj.asm_path, obj.asm_obj_path)

            if link_built_obj and built_obj_path is not None:
                if (
                    config.platform == "pe"
                    and link_step.name in config.icf_links
                    and (
                        lib_member is not None
                        or (obj.src_path is not None and file_is_c_cpp(obj.src_path))
                    )
                ):
                    # The shipped link folded identical functions (/OPT:ICF) onto one
                    # copy, which the split objects carry at its shipped address. Fold the
                    # recompiled unit's or library member's own copies onto them before
                    # linking; objdiff keeps reading the unfolded object.
                    folded = built_obj_path.with_suffix(".fold.o")
                    if lib_member is not None and obj_path is not None:
                        # build/lib holds one extraction for every version: keep the
                        # version's fold beside its split object.
                        folded = Path(obj_path).with_suffix(".fold.o")
                    config_dir = config.config_path.parent
                    # A DLL's units resolve against the module's own symbols and splits.
                    fold_args = ""
                    if link_step.module_id != 0:
                        config_dir = config_dir / link_step.name
                        fold_args = f"--module {link_step.name}"
                    # The static functions link.exe folded across units (see icf_static_folds).
                    # Mangled names hold shell glob characters (`?`): quote them on POSIX.
                    for name in config.icf_static_folds.get(link_step.name, []):
                        quoted = subprocess.list2cmdline([name]) if is_windows() else shlex.quote(name)
                        fold_args += f" --fold-static {quoted.replace('$', '$$')}"
                    # A link from libraries loads members in the order objects list what
                    # they need. A recompiled unit lacks the references its original had
                    # from code the link dropped, and a library member the ones the
                    # configuration adds: both take their split object's list.
                    needs = []
                    if obj_path is not None and config.link_libraries(link_step.name) is not None:
                        needs = [Path(obj_path)]
                        fold_args += f" --needs {serialize_path(Path(obj_path))}"
                    n.build(
                        outputs=folded,
                        rule="fold",
                        inputs=built_obj_path,
                        implicit=[dtk, config.config_path, config_dir / "symbols.txt", config_dir / "splits.txt", *needs],
                        variables={
                            "unit": obj.name,
                            "config": serialize_path(config.config_path),
                            "fold_args": fold_args,
                        },
                    )
                    built_obj_path = folded
            # An archive link takes dtk's object, or the member the libraries held.
            entry: Dict[str, Any] = {
                "unit": obj_name,
                "archive_obj": built_obj_path if link_built_obj and built_obj_path is not None else Path(obj_path) if obj_path else None,
                "lib": obj.options["lib"] if obj.options["static_library"] else None,
                # The library's own member, as its file holds it.
                "member": lib_member is not None and link_built_obj and built_obj_path is not None,
            }
            if link_built_obj and built_obj_path is not None:
                # Use the source-built object
                link_step.add(built_obj_path, **entry)
            elif obj_path is not None:
                # Use the original (extracted) object
                link_step.add(Path(obj_path), **entry)

        # Add DOL link step
        link_step = LinkStep(build_config)
        for unit in build_config["units"]:
            add_unit(unit, link_step)
        link_steps.append(link_step)

        if config.build_rels:
            # Add REL link steps
            for module in build_config["modules"]:
                module_link_step = LinkStep(module)
                linker_made = config.linker_made(module)
                for unit in module["units"]:
                    if unit["name"] in linker_made:
                        continue
                    add_unit(unit, module_link_step)
                # Add empty object to empty RELs
                if len(module_link_step.inputs) == 0:
                    if config.rel_empty_file is None:
                        sys.exit("ProjectConfig.rel_empty_file missing")
                    add_unit(
                        {
                            "object": None,
                            "name": config.rel_empty_file,
                            "autogenerated": True,
                        },
                        module_link_step,
                    )
                link_steps.append(module_link_step)
        n.newline()

        if linker_provided_units:
            # Held-back units are named by address, so a splits.txt edit silently
            # turns the hold-back into a no-op and the region gets linked twice.
            sys.exit(f"linker_provided_units not in the build config: {sorted(linker_provided_units)}")

        if linker_padding_units:
            sys.exit(f"linker_padding_units not in the build config: {sorted(linker_padding_units)}")

        if missing_source:
            sys.exit(
                "Source files not found:\n"
                + "\n".join(missing_source)
                + "\nEnsure the files exist or correct the 'source' option in configure.py."
            )

        if missing_config:
            sys.exit(
                "Missing configuration:\n"
                + "\n".join(missing_config)
                + "\nAdd Object entries in configure.py's config.libs for these units."
            )

        if config.platform == "pe":
            # Check if CL exists for each used compiler version
            for compiler_version in used_compiler_versions:
                if compilers is not None and config.compilers_path:
                    if compiler_version in config.extra_compilers:
                        continue  # downloaded; nothing to check locally
                    cl_path = compilers / compiler_version / "cl.exe"
                    if not os.path.exists(cl_path):
                        sys.exit(f"Compiler {cl_path} does not exist")
        else:
            # Check if all compiler versions exist
            for compiler_version in used_compiler_versions:
                mw_path = compilers / compiler_version / "mwcceppc.exe"
                if config.compilers_path and not os.path.exists(mw_path):
                    sys.exit(f"Compiler {mw_path} does not exist")

            # Check if linker exists
            mw_path = compilers / str(config.linker_version) / "mwldeppc.exe"
            if config.compilers_path and not os.path.exists(mw_path):
                sys.exit(f"Linker {mw_path} does not exist")

        # Add all build steps needed before we link and after compiling objects
        write_custom_step("post-compile", "pre-compile")

        ###
        # Link
        ###
        for step in link_steps:
            step.write(n)
            link_outputs.append(step.output())
        n.newline()

        # Add all build steps needed after linking and before native format generation
        write_custom_step("post-link", "post-compile")

        if config.platform == "dol":
            ###
            # Generate DOL
            ###
            n.build(
                outputs=link_steps[0].output(),
                rule="elf2dol",
                inputs=link_steps[0].partial_output(),
                implicit=dtk,
                order_only="post-link",
            )

        ###
        # Generate RELs (DOL only)
        ###
        if config.platform == "dol":
            n.comment("Generate REL(s)")
            flags = "-w"
            if len(build_config["links"]) > 1:
                flags += " -q"
            n.rule(
                name="makerel",
                command=f"{dtk} rel make {flags} -c $config $names @$rspfile",
                description="REL",
                rspfile="$rspfile",
                rspfile_content="$in_newline",
            )
            generated_rels: List[str] = []
            for idx, link in enumerate(build_config["links"]):
                # Map module names to link steps
                link_steps_local = list(
                    filter(
                        lambda step: step.name in link["modules"],
                        link_steps,
                    )
                )
                link_steps_local.sort(key=lambda step: step.module_id)
                # RELs can be the output of multiple link steps,
                # so we need to filter out duplicates
                rels_to_generate = list(
                    filter(
                        lambda step: step.module_id != 0
                        and step.name not in generated_rels,
                        link_steps_local,
                    )
                )
                if len(rels_to_generate) == 0:
                    continue
                generated_rels.extend(map(lambda step: step.name, rels_to_generate))
                rel_outputs = list(
                    map(
                        lambda step: step.output(),
                        rels_to_generate,
                    )
                )
                rel_names = list(
                    map(
                        lambda step: step.name,
                        link_steps_local,
                    )
                )
                rel_names_arg = " ".join(map(lambda name: f"-n {name}", rel_names))
                n.build(
                    outputs=rel_outputs,
                    rule="makerel",
                    inputs=list(map(lambda step: step.partial_output(), link_steps_local)),
                    implicit=[dtk, config.config_path],
                    variables={
                        "config": config.config_path,
                        "rspfile": config.out_path() / f"rel{idx}.rsp",
                        "names": rel_names_arg,
                    },
                    order_only="post-link",
                )
                n.newline()

        # Add all build steps needed post-build (re-building archives and such)
        write_custom_step("post-build", "post-link")

        ###
        # Helper rule for building all source files
        ###
        n.comment("Build all source files")
        n.build(
            outputs="all_source",
            rule="phony",
            inputs=source_inputs,
        )
        n.newline()

        ###
        # Check hash
        ###
        n.comment("Check hash")
        ok_path = build_path / "ok"
        quiet = "-q " if len(link_steps) > 3 else ""
        n.rule(
            name="check",
            command=f"{dtk} shasum {quiet} -c $in -o $out",
            description="CHECK $in",
        )
        n.build(
            outputs=ok_path,
            rule="check",
            inputs=config.check_sha_path,
            implicit=[dtk, *link_outputs, *lib_archives.values()],
            order_only="post-build",
        )
        n.newline()

        ###
        # Calculate progress
        ###
        n.comment("Calculate progress")
        n.rule(
            name="progress",
            command=f"$python {configure_script} $configure_args progress",
            description="PROGRESS",
        )
        n.build(
            outputs="progress",
            rule="progress",
            implicit=[
                ok_path,
                configure_script,
                python_lib,
                report_path,
            ],
            order_only="post-build",
        )

        ###
        # Generate progress report
        ###
        n.comment("Generate progress report")
        n.rule(
            name="report",
            command=f"{objdiff} report generate $objdiff_report_args -o $out",
            description="REPORT",
        )
        n.build(
            outputs=report_path,
            rule="report",
            implicit=[objdiff, "objdiff.json", "all_source"],
            order_only="post-build",
        )

        n.comment("Phony edge that will always be considered dirty by ninja.")
        n.comment(
            "This can be used as an implicit to a target that should always be rerun, ignoring file modified times."
        )
        n.build(
            outputs="always",
            rule="phony",
        )
        n.newline()

        ###
        # Regression test progress reports
        ###
        report_baseline_path = build_path / "baseline.json"
        report_changes_path = build_path / "report_changes.json"
        changes_fmt = config.tools_dir / "changes_fmt.py"
        regressions_md = build_path / "regressions.md"
        n.comment(
            "Create a baseline progress report for later match regression testing"
        )
        n.build(
            outputs=report_baseline_path,
            rule="report",
            implicit=[objdiff, "all_source", "always"],
            order_only="post-build",
        )
        n.build(
            outputs="baseline",
            rule="phony",
            inputs=report_baseline_path,
        )
        n.comment("Check for any match regressions against the baseline")
        n.comment("Will fail if no baseline has been created")
        n.rule(
            name="report_changes",
            command=f"{objdiff} report changes --format json-pretty {report_baseline_path} $in -o $out",
            description="CHANGES",
        )
        n.build(
            outputs=report_changes_path,
            rule="report_changes",
            inputs=report_path,
            implicit=[objdiff, "always"],
        )
        n.rule(
            name="changes_fmt",
            command=f"$python {changes_fmt} $args $in",
            description="CHANGESFMT",
        )
        n.build(
            outputs="changes",
            rule="changes_fmt",
            inputs=report_changes_path,
            implicit=changes_fmt,
        )
        n.build(
            outputs="changes_all",
            rule="changes_fmt",
            inputs=report_changes_path,
            implicit=changes_fmt,
            variables={"args": "--all"},
        )
        n.rule(
            name="changes_md",
            command=f"$python {changes_fmt} $in -o $out",
            description="CHANGESFMT $out",
        )
        n.build(
            outputs=regressions_md,
            rule="changes_md",
            inputs=report_changes_path,
            implicit=changes_fmt,
        )
        n.newline()

        ###
        # Helper tools
        ###
        link_step_0 = link_steps[0]
        linked_output = link_step_0.partial_output()
        if config.platform == "pe":
            n.comment("Check for mismatching symbols")
            n.rule(
                name="coff_diff",
                command=f"{dtk} -L error coff diff $in",
                description=f"DIFF {linked_output}",
            )
            n.build(
                inputs=[config.config_path, linked_output],
                outputs="coff_diff",
                rule="coff_diff",
            )
            n.build(
                outputs="diff",
                rule="phony",
                inputs="coff_diff",
            )
            n.newline()

            n.comment("Apply symbols from linked PE")
            n.rule(
                name="coff_apply",
                command=f"{dtk} coff apply $in",
                description=f"APPLY {linked_output}",
            )
            n.build(
                inputs=[config.config_path, linked_output],
                outputs="coff_apply",
                rule="coff_apply",
                implicit=[ok_path],
            )
            n.build(
                outputs="apply",
                rule="phony",
                inputs="coff_apply",
            )
            n.newline()
        else:
            # TODO: make these rules work for RELs too
            n.comment("Check for mismatching symbols")
            n.rule(
                name="dol_diff",
                command=f"{dtk} -L error dol diff $in",
                description=f"DIFF {linked_output}",
            )
            n.build(
                inputs=[config.config_path, linked_output],
                outputs="dol_diff",
                rule="dol_diff",
            )
            n.build(
                outputs="diff",
                rule="phony",
                inputs="dol_diff",
            )
            n.newline()

            n.comment("Apply symbols from linked ELF")
            n.rule(
                name="dol_apply",
                command=f"{dtk} dol apply $in",
                description=f"APPLY {linked_output}",
            )
            n.build(
                inputs=[config.config_path, linked_output],
                outputs="dol_apply",
                rule="dol_apply",
                implicit=[ok_path],
            )
            n.build(
                outputs="apply",
                rule="phony",
                inputs="dol_apply",
            )
            n.newline()

    ###
    # Split
    ###
    build_config_path = build_path / "config.json"
    if config.platform == "pe":
        split_kind = "coff"
        split_desc = "Split COFF/PE into relocatable objects"
    else:
        split_kind = "dol"
        split_desc = "Split DOL into relocatable objects"
    # Steps that prepare the split input (e.g. normalizing the source binary).
    write_custom_step("pre-split")

    n.comment(split_desc)
    n.rule(
        name="split",
        command=f"{dtk} {split_kind} split $in $out_dir",
        description="SPLIT $in",
        depfile="$out_dir/dep",
        deps="gcc",
        restat=1,
    )
    # Augment the split config with verbatim library object paths so dtk can
    # import their authoritative symbol sizes. This folds interior references
    # into the real symbol + addend instead of per-element placeholder labels
    # the verbatim object never defines (which would link as undefined).
    split_config_path = config.config_path
    lib_object_entries = []
    lib_object_paths = []
    static_libs = config.static_libs or {}
    for obj in objects.values():
        extracted = lib_extracted_path(config, obj)
        # Entries are emitted for every verbatim object of a configured archive,
        # independent of build_config (which is None while ninja regenerates).
        # dtk skips any whose unit isn't present in the splits before opening it.
        if extracted is None or obj.options["lib_archive"] not in static_libs:
            continue
        lib_object_entries.append((config.library_link(obj.options["lib"]), obj.name, extracted.as_posix()))
        if extracted in lib_extracted_added:
            lib_object_paths.append(extracted)
    # Rewrite the top-level `object:` to a lexically-absolute path. The source
    # config points it at the preprocessed exe via `../../build/...`, which dtk
    # joins onto `object_base` and resolves *physically*; when `orig` is a symlink
    # (e.g. pointing at a shared build store) that climb escapes the repo. Using
    # os.path.abspath normalizes `..` lexically (without following symlinks) so the
    # split works regardless of how `orig` is materialized. dtk treats an absolute
    # `object` as authoritative and ignores `object_base` for it.
    lines = config.config_path.read_text(encoding="utf-8").splitlines(keepends=True)
    object_base = ""
    for line in lines:
        m = re.match(r"object_base:\s*(\S+)", line)
        if m:
            object_base = m.group(1)
            break
    rewritten = []
    for line in lines:
        m = re.match(r"(object:\s*)(\S+)(.*)", line)
        if m and not os.path.isabs(m.group(2)):
            abs_object = os.path.abspath(os.path.join(object_base, m.group(2)))
            line = f"{m.group(1)}{abs_object}{m.group(3)}\n"
        rewritten.append(line)
    lines = rewritten

    # `lib_objects` is a per-module setting: entries for a module DLL's units
    # go inside that module's block (matched by its `name:`), the rest at the
    # top level for the base image.
    module_starts = {}
    for i, line in enumerate(lines):
        m = re.match(r"  name:\s*(\S+)", line)
        if m and any(l.startswith("- ") for l in lines[max(0, i - 4):i]):
            module_starts[m.group(1)] = i
    by_module: Dict[Optional[str], List[Tuple[str, str]]] = {}
    for lib_name, unit, path in lib_object_entries:
        key = lib_name if lib_name in module_starts else None
        by_module.setdefault(key, []).append((unit, path))
    inserts = []
    for key, entries in by_module.items():
        indent = "" if key is None else "  "
        block = [f"{indent}lib_objects:"]
        for unit, path in entries:
            block.append(f"{indent}- unit: {unit}")
            block.append(f"{indent}  object: {path}")
        block_text = "\n".join(block) + "\n"
        if key is None:
            insert_at = next(
                (i for i, line in enumerate(lines) if line.startswith("modules:")),
                len(lines),
            )
        else:
            insert_at = module_starts[key] + 1
        inserts.append((insert_at, block_text))
    for insert_at, block_text in sorted(inserts, reverse=True):
        lines = lines[:insert_at] + [block_text] + lines[insert_at:]

    new_text = "".join(lines)
    split_config_path = build_path / "config.yml"
    split_config_path.parent.mkdir(parents=True, exist_ok=True)
    # Only touch it on a change: the split depends on this file, and the
    # reconfigure that follows every split would otherwise rewrite it with a
    # newer mtime and run the whole split a second time.
    if not split_config_path.is_file() or split_config_path.read_text(encoding="utf-8") != new_text:
        split_config_path.write_text(new_text, encoding="utf-8")
    n.build(
        inputs=split_config_path,
        outputs=build_config_path,
        # dtk rewrites only the objects that changed (restat).
        implicit_outputs=label_targets,
        rule="split",
        implicit=[dtk, config.config_path, *lib_object_paths],
        order_only="pre-split",
        variables={"out_dir": build_path},
    )
    n.newline()

    ###
    # Regenerate on change
    ###
    n.comment("Reconfigure on change")
    n.rule(
        name="configure",
        command=f"$python {configure_script} $configure_args",
        generator=True,
        description=f"RUN {configure_script}",
    )
    n.build(
        outputs=["build.ninja", "objdiff.json"],
        rule="configure",
        implicit=[
            build_config_path,
            configure_script,
            python_lib,
            python_lib_dir / "ninja_syntax.py",
            *(config.reconfig_deps or []),
        ],
    )
    n.newline()

    ###
    # Default rule
    ###
    n.comment("Default rule")
    if build_config:
        if config.non_matching:
            n.default(link_outputs)
        elif config.progress:
            n.default("progress")
        else:
            n.default(ok_path)
    else:
        n.default(build_config_path)

    # Write build.ninja
    with open("build.ninja", "w", encoding="utf-8") as f:
        f.write(out.getvalue())
    out.close()


# Generate objdiff.json
def generate_objdiff_config(
    config: ProjectConfig,
    objects: Dict[str, Object],
    build_config: Optional[BuildConfig],
) -> None:
    if build_config is None:
        return

    # Load existing objdiff.json
    existing_units = {}
    if Path("objdiff.json").is_file():
        with open("objdiff.json", "r", encoding="utf-8") as r:
            existing_config = json.load(r)
            existing_units = {unit["name"]: unit for unit in existing_config["units"]}

    if config.ninja_path:
        ninja = str(config.ninja_path.absolute())
    else:
        ninja = "ninja"

    objdiff_config: Dict[str, Any] = {
        "min_version": "2.0.0-beta.5",
        "custom_make": ninja,
        "build_target": False,
        "watch_patterns": [
            "*.c",
            "*.cc",
            "*.cp",
            "*.cpp",
            "*.cxx",
            "*.c++",
            "*.h",
            "*.hh",
            "*.hp",
            "*.hpp",
            "*.hxx",
            "*.h++",
            "*.pch",
            "*.pch++",
            "*.inc",
            "*.py",
            "*.yml",
            "*.txt",
            "*.json",
        ],
        "units": [],
        "progress_categories": [],
    }

    # decomp.me compiler name mapping
    COMPILER_MAP = {
        "GC/1.0": "mwcc_233_144",
        "GC/1.1": "mwcc_233_159",
        "GC/1.1p1": "mwcc_233_159p1",
        "GC/1.2.5": "mwcc_233_163",
        "GC/1.2.5e": "mwcc_233_163e",
        "GC/1.2.5n": "mwcc_233_163n",
        "GC/1.3": "mwcc_242_53",
        "GC/1.3.2": "mwcc_242_81",
        "GC/1.3.2r": "mwcc_242_81r",
        "GC/2.0": "mwcc_247_92",
        "GC/2.0p1": "mwcc_247_92p1",
        "GC/2.5": "mwcc_247_105",
        "GC/2.6": "mwcc_247_107",
        "GC/2.7": "mwcc_247_108",
        "GC/3.0a3": "mwcc_41_51213",
        "GC/3.0a3.2": "mwcc_41_60126",
        "GC/3.0a3.3": "mwcc_41_60209",
        "GC/3.0a3.4": "mwcc_42_60308",
        "GC/3.0a5": "mwcc_42_60422",
        "GC/3.0a5.2": "mwcc_41_60831",
        "GC/3.0": "mwcc_41_60831",
        "Wii/1.0RC1": "mwcc_42_140",
        "Wii/0x4201_127": "mwcc_42_142",
        "Wii/1.0a": "mwcc_42_142",
        "Wii/1.0": "mwcc_43_145",
        "Wii/1.1": "mwcc_43_151",
        "Wii/1.3": "mwcc_43_172",
        "Wii/1.5": "mwcc_43_188",
        "Wii/1.6": "mwcc_43_202",
        "Wii/1.7": "mwcc_43_213",
        "MSVC/6.4": "msvc6.4",
        "MSVC/6.5": "msvc6.5",
        "MSVC/7.0": "msvc7.0",
        "ICC/5.0.1": "icc5.0.1-010525z",
    }

    def add_unit(
        build_obj: BuildConfigUnit, module_name: str, progress_categories: List[str]
    ) -> None:
        obj_path, obj_name = build_obj["object"], build_obj["name"]
        base_object = Path(obj_name).with_suffix("")
        name = str(Path(module_name) / base_object).replace(os.sep, "/")
        unit_config: Dict[str, Any] = {
            "name": name,
            "target_path": obj_path,
            "base_path": None,
            "scratch": None,
            "metadata": {
                "complete": None,
                "reverse_fn_order": None,
                "source_path": None,
                "progress_categories": progress_categories,
                "auto_generated": build_obj["autogenerated"],
            },
            "symbol_mappings": None,
        }

        # Preserve existing symbol mappings
        existing_unit = existing_units.get(name)
        if existing_unit is not None:
            unit_config["symbol_mappings"] = existing_unit.get("symbol_mappings")

        obj = objects.get(obj_name)
        if obj is None:
            objdiff_config["units"].append(unit_config)
            return

        src_exists = obj.src_path is not None and obj.src_path.exists()
        src_is_obj = src_exists and file_is_obj(obj.src_path)
        lib_obj = lib_extracted_path(config, obj)
        if lib_obj is not None:
            # Object extracted verbatim from a downloaded static library: diff
            # against the extracted member itself (it is the base, and a
            # completed object is a 1:1 match).
            unit_config["base_path"] = lib_obj
            unit_config["metadata"]["source_path"] = obj.options["lib_member"]
        elif src_exists:
            # Prebuilt objects are linked verbatim, so the base is the source
            # object itself rather than a compiled output.
            unit_config["base_path"] = (
                obj.src_path if src_is_obj else obj.src_obj_path
            )
            unit_config["metadata"]["source_path"] = obj.src_path

        # Filter out include directories
        def keep_flag(flag):
            return (
                not flag.startswith("-i ")
                and not flag.startswith("-i-")
                and not flag.startswith("-I ")
                and not flag.startswith("-I+")
                and not flag.startswith("-I-")
                and not flag.startswith("/i ")
                and not flag.startswith("/i-")
                and not flag.startswith("/I ")
                and not flag.startswith("/I+")
                and not flag.startswith("/I-")
            )

        all_cflags = list(
            filter(keep_flag, obj.options["cflags"] + obj.options["extra_cflags"])
        )
        reverse_fn_order = False
        for flag in all_cflags:
            if not flag.startswith("-inline "):
                continue
            for value in flag.split(" ")[1].split(","):
                if value == "deferred":
                    reverse_fn_order = True
                elif value == "nodeferred":
                    reverse_fn_order = False

        compiler_version = COMPILER_MAP.get(obj.options["compiler_version"])
        if compiler_version is None:
            print(f"Missing scratch compiler mapping for {obj.options['compiler_version']}")
        else:
            # decomp.me splits its flags as a POSIX shell does.
            cflags_str = make_flags_str(all_cflags, windows=False)
            if src_exists and obj.src_path.suffix.lower() in (".cpp", ".cxx", ".cc"):
                cflags_str += " /TP"
            # A preset overrides the compiler and flags sent here, so only objects
            # built with the default compiler may use it.
            preset_id = obj.options["scratch_preset_id"]
            if obj.options["compiler_version"] != config.linker_version:
                preset_id = None
            unit_config["scratch"] = {
                "platform": "win32",
                "compiler": compiler_version,
                "c_flags": cflags_str,
                "preset_id": preset_id,
            }
            if src_exists and not src_is_obj:
                unit_config["scratch"].update(
                    {
                        "ctx_path": obj.ctx_path,
                        "build_ctx": True,
                    }
                )
        category_opt: Union[List[str], str] = obj.options["progress_category"]
        if isinstance(category_opt, list):
            progress_categories.extend(category_opt)
        elif category_opt is not None:
            progress_categories.append(category_opt)
        if obj.options["objdiff_options"]:
            unit_config["options"] = obj.options["objdiff_options"]
        unit_config["metadata"].update(
            {
                "complete": (
                    obj.completed if (src_exists or lib_obj is not None) else None
                ),
                "reverse_fn_order": reverse_fn_order,
                "progress_categories": progress_categories,
            }
        )
        objdiff_config["units"].append(unit_config)

    # Add DOL units
    for unit in build_config["units"]:
        if unit["name"] in config.linker_padding_units.get(build_config["name"], []):
            continue
        progress_categories = []
        # Only include a "dol" category if there are any modules
        # Otherwise it's redundant with the global report measures
        if len(build_config["modules"]) > 0:
            progress_categories.append("dol")
        add_unit(unit, build_config["name"], progress_categories)

    for module in build_config["modules"]:
        linker_made = config.linker_made(module)
        for unit in module["units"]:
            if unit["name"] in linker_made:
                continue
            if unit["name"] in config.linker_padding_units.get(module["name"], []):
                continue
            # A PE .data section has VirtualSize > SizeOfRawData, and the zero-fill
            # tail is not covered by any split in these modules, so dtk's filler
            # symbol runs past the raw data and objdiff rejects the unit
            # ("size out of section bounds"). Drop just that one autogenerated
            # whole-section blob; every code unit is still reported.
            if (
                config.platform == "pe"
                and unit.get("autogenerated", False)
                and unit.get("code_size", 0) == 0
                and unit["name"].endswith("_data")
            ):
                continue
            progress_categories = []
            if config.progress_modules:
                progress_categories.append("modules")
            if config.progress_each_module:
                progress_categories.append(module["name"])
            add_unit(unit, module["name"], progress_categories)

    # Add progress categories
    def add_category(id: str, name: str):
        objdiff_config["progress_categories"].append(
            {
                "id": id,
                "name": name,
            }
        )

    # The base image and its breakdown first, the modules and theirs last
    if len(build_config["modules"]) > 0:
        add_category("dol", config.progress_base_name)
    # Leave out the categories no unit of this version is in
    used_categories = {
        category for unit in objdiff_config["units"] for category in unit["metadata"]["progress_categories"]
    }
    for category in config.progress_categories:
        if category.id in used_categories:
            add_category(category.id, category.name)
    if len(build_config["modules"]) > 0:
        if config.progress_modules:
            add_category("modules", config.progress_modules_name)
        if config.progress_each_module:
            for module in build_config["modules"]:
                add_category(module["name"], module["name"])

    def cleandict(d):
        if isinstance(d, dict):
            return {k: cleandict(v) for k, v in d.items() if v is not None}
        elif isinstance(d, list):
            return [cleandict(v) for v in d]
        else:
            return d

    # Write objdiff.json
    with open("objdiff.json", "w", encoding="utf-8") as w:

        def unix_path(input: Any) -> str:
            return str(input).replace(os.sep, "/") if input else ""

        json.dump(cleandict(objdiff_config), w, indent=2, default=unix_path)


def generate_compile_commands(
    config: ProjectConfig,
    objects: Dict[str, Object],
    build_config: Optional[BuildConfig],
) -> None:
    if build_config is None or not config.generate_compile_commands:
        return

    # The following code attempts to convert mwcc flags to clang flags
    # for use with clangd.

    # Flags to ignore explicitly
    CFLAG_IGNORE: Set[str] = {
        # Search order modifier
        # Has a different meaning to Clang, and would otherwise
        # be picked up by the include passthrough prefix
        "-I-",
        "-i-",
    }
    CFLAG_IGNORE_PREFIX: Tuple[str, ...] = (
        # Recursive includes are not supported by modern compilers
        "-ir ",
    )

    # Flags to replace
    CFLAG_REPLACE: Dict[str, str] = {}
    CFLAG_REPLACE_PREFIX: Tuple[Tuple[str, str], ...] = (
        # Includes
        ("-i ", "-I"),
        ("-I ", "-I"),
        ("-I+", "-I"),
        # Defines
        ("-d ", "-D"),
        ("-D ", "-D"),
        ("-D+", "-D"),
    )

    # Flags with a finite set of options
    CFLAG_REPLACE_OPTIONS: Tuple[Tuple[str, Dict[str, Tuple[str, ...]]], ...] = (
        # Exceptions
        (
            "-Cpp_exceptions",
            {
                "off": ("-fno-cxx-exceptions",),
                "on": ("-fcxx-exceptions",),
            },
        ),
        # RTTI
        (
            "-RTTI",
            {
                "off": ("-fno-rtti",),
                "on": ("-frtti",),
            },
        ),
        # Language configuration
        (
            "-lang",
            {
                "c": ("--language=c", "--std=c99"),
                "c99": ("--language=c", "--std=c99"),
                "c++": ("--language=c++", "--std=c++98"),
                "cplus": ("--language=c++", "--std=c++98"),
            },
        ),
        # Enum size
        (
            "-enum",
            {
                "min": ("-fshort-enums",),
                "int": ("-fno-short-enums",),
            },
        ),
        # Common BSS
        (
            "-common",
            {
                "off": ("-fno-common",),
                "on": ("-fcommon",),
            },
        ),
    )

    # Flags to pass through
    CFLAG_PASSTHROUGH: Set[str] = set()
    CFLAG_PASSTHROUGH_PREFIX: Tuple[str, ...] = (
        "-I",  # includes
        "-D",  # defines
        "/I",  # MSVC-style includes
        "/D",  # MSVC-style defines
    )

    clangd_config = []

    def add_unit(build_obj: BuildConfigUnit) -> None:
        obj = objects.get(build_obj["name"])
        if obj is None:
            return

        # Skip unresolved objects
        if (
            obj.src_path is None
            or obj.src_obj_path is None
            or not file_is_c_cpp(obj.src_path)
        ):
            return

        # Gather cflags for source file
        cflags: list[str] = []

        def append_cflags(flags: Iterable[str]) -> None:
            # Match a flag against either a set of concrete flags, or a set of prefixes.
            def flag_match(
                flag: str, concrete: Set[str], prefixes: Tuple[str, ...]
            ) -> bool:
                if flag in concrete:
                    return True

                for prefix in prefixes:
                    if flag.startswith(prefix):
                        return True

                return False

            # Determine whether a flag should be ignored.
            def should_ignore(flag: str) -> bool:
                return flag_match(flag, CFLAG_IGNORE, CFLAG_IGNORE_PREFIX)

            # Determine whether a flag should be passed through.
            def should_passthrough(flag: str) -> bool:
                return flag_match(flag, CFLAG_PASSTHROUGH, CFLAG_PASSTHROUGH_PREFIX)

            # Attempts replacement for the given flag.
            def try_replace(flag: str) -> bool:
                replacement = CFLAG_REPLACE.get(flag)
                if replacement is not None:
                    cflags.append(replacement)
                    return True

                for prefix, replacement in CFLAG_REPLACE_PREFIX:
                    if flag.startswith(prefix):
                        cflags.append(flag.replace(prefix, replacement, 1))
                        return True

                for prefix, options in CFLAG_REPLACE_OPTIONS:
                    if not flag.startswith(prefix):
                        continue

                    # "-lang c99" and "-lang=c99" are both generally valid option forms
                    option = flag.removeprefix(prefix).removeprefix("=").lstrip()
                    replacements = options.get(option)
                    if replacements is not None:
                        cflags.extend(replacements)

                    return True

                return False

            # Flags that take a value as the next element
            CFLAG_TWO_PART: Tuple[str, ...] = (
                "-i",
                "-I",
                "-I+",
                "-d",
                "-D",
                "-D+",
                "/i",
                "/I",
                "/I+",
                "/d",
                "/D",
                "/D+",
            )

            # Include flags (subset of TWO_PART) that should become /external:I
            # for paths under build/, so clangd treats compiler/SDK headers as
            # external and suppresses noisy diagnostics from them.
            CFLAG_INCLUDE: Set[str] = {
                "-i",
                "-I",
                "-I+",
                "/i",
                "/I",
                "/I+",
            }

            flags_iter = iter(flags)
            for flag in flags_iter:
                # Ignore flags first
                if should_ignore(flag):
                    continue

                # Then find replacements
                if try_replace(flag):
                    continue

                # Pass flags through last
                if should_passthrough(flag):
                    # Consume the next element if this flag takes a value argument
                    if flag in CFLAG_TWO_PART:
                        try:
                            value = next(flags_iter)
                            if flag in CFLAG_INCLUDE and value.startswith("build/compilers/"):
                                cflags.append("/external:I")
                            else:
                                cflags.append(flag)
                            cflags.append(value)
                        except StopIteration:
                            cflags.append(flag)
                    else:
                        cflags.append(flag)
                    continue

        append_cflags(obj.options["cflags"])
        append_cflags(obj.options["extra_cflags"])
        cflags.extend(config.extra_clang_flags)
        cflags.extend(obj.options["extra_clang_flags"])

        unit_config = {
            "directory": Path.cwd(),
            "file": obj.src_path,
            "output": obj.src_obj_path,
            "arguments": [
                "clang-cl",
                "--target=i686-pc-windows-msvc",
                "-nostdinc",
                "-fno-builtin",
                *cflags,
                "-c",
                obj.src_path,
                "-o",
                obj.src_obj_path,
            ],
        }
        clangd_config.append(unit_config)

    # Add DOL units
    for unit in build_config["units"]:
        add_unit(unit)

    # Add REL units
    for module in build_config["modules"]:
        for unit in module["units"]:
            add_unit(unit)

    # Write compile_commands.json
    with open("compile_commands.json", "w", encoding="utf-8") as w:

        def default_format(o):
            if isinstance(o, Path):
                return o.resolve().as_posix()
            return str(o)

        json.dump(clangd_config, w, indent=2, default=default_format)


# Print progress information from objdiff report
def calculate_progress(config: ProjectConfig) -> None:
    config.validate()
    out_path = config.out_path()
    report_path = out_path / "report.json"
    if not report_path.is_file():
        sys.exit(f"Report file {report_path} does not exist")

    report_data: Dict[str, Any] = {}
    with open(report_path, "r", encoding="utf-8") as f:
        report_data = json.load(f)

    # Convert string numbers (u64) to int
    def convert_numbers(data: Dict[str, Any]) -> None:
        for key, value in data.items():
            if isinstance(value, str) and value.isdigit():
                data[key] = int(value)

    convert_numbers(report_data["measures"])
    for category in report_data.get("categories", []):
        convert_numbers(category["measures"])

    # Output to GitHub Actions job summary, if available
    summary_path = os.getenv("GITHUB_STEP_SUMMARY")
    summary_file: Optional[IO[str]] = None
    if summary_path:
        summary_file = open(summary_path, "a", encoding="utf-8")
        summary_file.write("```\n")

    def progress_print(s: str) -> None:
        print(s)
        if summary_file:
            summary_file.write(s + "\n")

    # Print human-readable progress
    progress_print("Progress:")

    def print_category(name: str, measures: Dict[str, Any]) -> None:
        total_code = measures.get("total_code", 0)
        matched_code = measures.get("matched_code", 0)
        matched_code_percent = measures.get("matched_code_percent", 0)
        total_data = measures.get("total_data", 0)
        matched_data = measures.get("matched_data", 0)
        matched_data_percent = measures.get("matched_data_percent", 0)
        total_functions = measures.get("total_functions", 0)
        matched_functions = measures.get("matched_functions", 0)
        complete_code_percent = measures.get("complete_code_percent", 0)
        total_units = measures.get("total_units", 0)
        complete_units = measures.get("complete_units", 0)

        progress_print(
            f"  {name}: {matched_code_percent:.2f}% matched, {complete_code_percent:.2f}% linked ({complete_units} / {total_units} files)"
        )
        progress_print(
            f"    Code: {matched_code} / {total_code} bytes ({matched_functions} / {total_functions} functions)"
        )
        progress_print(
            f"    Data: {matched_data} / {total_data} bytes ({matched_data_percent:.2f}%)"
        )

    print_category("All", report_data["measures"])
    for category in report_data.get("categories", []):
        if config.print_progress_categories is True or (
            isinstance(config.print_progress_categories, list)
            and category["id"] in config.print_progress_categories
        ):
            print_category(category["name"], category["measures"])

    if config.progress_use_fancy:
        measures = report_data["measures"]
        total_code = measures.get("total_code", 0)
        total_data = measures.get("total_data", 0)
        if total_code == 0 or total_data == 0:
            return
        code_frac = measures.get("complete_code", 0) / total_code
        data_frac = measures.get("complete_data", 0) / total_data

        progress_print(
            "\nYou have {} out of {} {} and {} out of {} {}.".format(
                math.floor(code_frac * config.progress_code_fancy_frac),
                config.progress_code_fancy_frac,
                config.progress_code_fancy_item,
                math.floor(data_frac * config.progress_data_fancy_frac),
                config.progress_data_fancy_frac,
                config.progress_data_fancy_item,
            )
        )

    # Finalize GitHub Actions job summary
    if summary_file:
        summary_file.write("```\n")
        summary_file.close()
