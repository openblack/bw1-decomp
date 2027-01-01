#include "PSysAtomCore.h"

#include "Alignment.h" /* For GAlignment */
#include "Audio.h"     /* For GAudio */
#include "Camera.h"    /* For GCamera */
#include "Chain.h"     /* For Chain */
#include "Game.h"      /* For GGame */
#include "GameTimeConstants.h"
#include "Global.h" /* For GGlobal */
#include "HalfLifeConstants.h"
#include "PSysBaseModifiers.h"  /* For AtomCollectionModifier */
#include "PSysFileData.h"       /* For PSysFileData */
#include "PSysGlobal.h"         /* For PSysGlobal */
#include "PSysManager.h"        /* For PSysManager */
#include "PSysRenderParticle.h" /* For RenderParticle */
#include "PSysSound.h"          /* For PSysSound */
#include "Player.h"             /* For GPlayer */
#include "SoundMap.h"           /* For GSoundMap */

#include <Lionhead/LH3DLib/development/LH3DIsland.h>      /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DLandscape.h>   /* For LHPoint::SetToLandAltitude */
#include <Lionhead/LH3DLib/development/LH3DMath.h>        /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LHMatrixHelpers.h> /* For SetRotationZ */

// BW1W120 00d4e108 BW1M119 01b41ea4
static const LHPoint NoParentVelocity(0.0f, 0.0f, 0.0f);

// BW1W120 009354c4 BW1M119 0164e1c8
static const float SpeedOfSound = 347.0f;

long AtomCore::NumCores = 0;
long AtomCollection::NumCollections = 0;

void AtomCore::OnClearMap() {}

AtomCore* AtomCore::Create()
{
	AtomCore* core = NEW(46) AtomCore();
	core->RandomSeed = PSysManager::PSysRand(ATOM_CORE_RANDOM_SEED_COUNT);
	return core;
}

AtomCore::AtomCore()
	: Previous(NULL), Next(NULL), Velocity(0.0f, 0.0f, 0.0f), BirthTime(-1.0f), BaseScale(1.0f), Scale(1.0f),
	  StretchHeight(1.0f), LocalPos(0.0f, 0.0f, 0.0f), Colour(0xffffffff), Specular(0), DrawOnFirstUpdate(false),
	  DrawPosState(DRAW_POS_STATE_NEW), HasBeenDeflected(false), InUse(false), PreviousFrameTime(0.0f), FrameTime(0.0f),
	  GravityScale(1.0f), Collection(NULL), Offset(NULL), Particle(NULL)
{
	NumCores++;
	RotationMatrix.SetIdentity();
	RandomSeed = 0;
}

uint32_t AtomCore::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_CORE;
}

char* AtomCore::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

AtomCore::~AtomCore()
{
	DeleteSubCollections();
	if (Particle != NULL)
	{
		delete Particle;
		Particle = NULL;
	}
	while (true)
	{
		PSysSound* sound = Sounds.First;
		if (sound == NULL)
		{
			break;
		}
		sound->Core = NULL;
		Sounds.RemoveFromList(sound);
	}
	while (true)
	{
		BaseAtomModifierData* data = ModifierData.First;
		if (data == NULL)
		{
			break;
		}
		ModifierData.DeleteFromList(data);
	}
	if (Offset != NULL)
	{
		Offset->DecReference();
		Offset = NULL;
	}
	NumCores--;
}

void AtomCore::SetDrawOffset(DrawOffset* offset)
{
	if (Offset != NULL)
	{
		Offset->DecReference();
	}
	Offset = offset;
	offset->AddReference();
}

void AtomCore::DeleteSubCollections()
{
	while (true)
	{
		AtomCollection* collection = SubCollections.First;
		if (collection == NULL)
		{
			break;
		}
		SubCollections.DeleteFromList(collection);
	}
}

void AtomCore::AddSubCollections(const GJArray<long>& groups)
{
	for (long i = 0; i < groups.GetSize(); i++)
	{
		long group = groups.Entry(i);
		if (group != -1)
		{
			Collection->Manager->CreateCollection(group, this);
		}
	}
}

void AtomCore::AddSubCollection(long group)
{
	if (group != -1)
	{
		Collection->Manager->CreateCollection(group, this);
	}
}

void AtomCore::MoveToBaseGroup(long group)
{
	PSysManager* manager = Collection->Manager;
	MoveToCollection(manager->FindBaseCollection(group));
}

void AtomCore::MoveToCollection(AtomCollection* collection)
{
	if (Collection != NULL)
	{
		Collection->Atoms.RemoveFromList(this);
	}
	Collection = collection;
	if (Collection != NULL)
	{
		Collection->Atoms.InsertIntoList(this);
	}
}

float AtomCore::GetRadius()
{
	if (Particle == NULL)
	{
		return 1.0f;
	}
	return Particle->GetRadius(Scale * BaseScale);
}

long AtomCore::GetIndexInCollection()
{
	long index = 0;
	for (AtomCore* atom = Collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		if (atom == this)
		{
			return index;
		}
		index++;
	}
	return 0;
}

float AtomCore::GetAtomAge() const
{
	PSysManager* manager = Collection->Manager;
	if (manager == NULL)
	{
		return 0.0f;
	}
	return manager->Age - BirthTime;
}

void AtomCore::SetAtomAge(float age)
{
	PSysManager* manager = Collection->Manager;
	if (manager != NULL)
	{
		BirthTime = manager->Age - age;
	}
}

void AtomCore::LocalToGlobal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->LocalToGlobal(pos);
	}
}

void AtomCore::LocalToGlobal(LHMatrix* matrix) const
{
	if (Collection != NULL)
	{
		Collection->LocalToGlobal(matrix);
	}
}

void AtomCore::GlobalToLocal(LHPoint* pos) const
{
	if (Collection != NULL)
	{
		Collection->GlobalToLocal(pos);
	}
}

void AtomCore::GlobalToLocal(LHMatrix* matrix) const
{
	if (Collection != NULL)
	{
		Collection->GlobalToLocal(matrix);
	}
}

void AtomCore::CalculateGlobalPos(LHPoint* pos) const
{
	*pos = LocalPos;
	LocalToGlobal(pos);
}

void AtomCore::CompLocalMatrix(LHMatrix* matrix) const
{
	*matrix = RotationMatrix;
	float scale = Scale * BaseScale;
	float stretchedScale = scale * StretchHeight;
	matrix->GetVectorX().x *= scale;
	matrix->GetVectorX().y *= scale;
	matrix->GetVectorX().z *= scale;
	matrix->GetVectorY().x *= stretchedScale;
	matrix->GetVectorY().y *= stretchedScale;
	matrix->GetVectorY().z *= stretchedScale;
	matrix->GetVectorZ().x *= scale;
	matrix->GetVectorZ().y *= scale;
	matrix->GetVectorZ().z *= scale;
	matrix->GetPos().x = LocalPos.x;
	matrix->GetPos().y = LocalPos.y;
	matrix->GetPos().z = LocalPos.z;
}

void AtomCore::CalculateGlobalPos(LHMatrix* matrix) const
{
	CompLocalMatrix(matrix);
	LocalToGlobal(matrix);
}

void AtomCore::GetRandomSurfacePos(LHPoint* pos) const
{
	if (Particle != NULL)
	{
		LHMatrix matrix;
		CalculateGlobalPos(&matrix);
		Particle->GetRandomSurfacePos(matrix, pos);
	}
}

void AtomCore::CalculateDrawPos(const CalculateDrawPosInfo* parent_info)
{
	DrawPosInfo = LastDrawPosInfo;
	if (parent_info != NULL)
	{
		LastDrawPosInfo = *parent_info;
		LHMatrix local;
		CompLocalMatrix(&local);
		LastDrawPosInfo.Transform.PreMultiply(local);
		LastDrawPosInfo.Scale *= GetCombinedScale();
	}
	else
	{
		CompLocalMatrix(&LastDrawPosInfo.Transform);
		LastDrawPosInfo.Scale = GetCombinedScale();
	}
	const CalculateDrawPosInfo* childInfo = Collection->TransmitsTransform ? &LastDrawPosInfo : parent_info;
	LastDrawPosInfo.Alpha = GetAlpha();
	uint8_t alpha = Collection->Alpha;
	if (alpha != LH3D_COLOR_OPAQUE)
	{
		LastDrawPosInfo.Alpha = LastDrawPosInfo.Alpha * alpha / LH3D_COLOR_OPAQUE;
	}
	for (AtomCollection* sub = SubCollections.First; sub != NULL; sub = sub->Next)
	{
		sub->CalculateDrawPos(childInfo);
	}

	if (DrawPosState != DRAW_POS_STATE_READY)
	{
		if (DrawPosState == DRAW_POS_STATE_FIRST_UPDATE)
		{
			DrawPosState = DRAW_POS_STATE_READY;
		}
		else if (DrawPosState == DRAW_POS_STATE_NEW)
		{
			DrawPosInfo = LastDrawPosInfo;
			DrawPosState = DRAW_POS_STATE_FIRST_UPDATE;
		}
	}

	PreviousFrameTime = FrameTime;
	if (PSysGlobal::AnimateAtoms && AnimInfo.Loop == true)
	{
		FrameTime = AnimInfo.FrameRate * PSysManager::TimeStep + PreviousFrameTime;
		float wrapTime = 2.0f * AnimInfo.FrameCount;
		if (AnimInfo.FrameRate > 0.0f)
		{
			while (FrameTime > wrapTime && PreviousFrameTime > wrapTime)
			{
				FrameTime -= AnimInfo.FrameCount;
				PreviousFrameTime -= AnimInfo.FrameCount;
			}
		}
		else
		{
			while (FrameTime < 0.0f || PreviousFrameTime < 0.0f)
			{
				FrameTime += wrapTime;
				PreviousFrameTime += wrapTime;
			}
		}
	}
	if (PSysGlobal::UpdateParticles && Particle != NULL)
	{
		Particle->GameUpdate(this);
	}
}

long AtomCore::GetFrame() const
{
	return (long)fmodf(FrameTime, (float)AnimInfo.FrameCount);
}

void AtomCore::SetFrame(long frame)
{
	PreviousFrameTime = frame;
	FrameTime = frame;
}

void AtomCore::SetRotationMatrix(const LHMatrix& matrix)
{
	RotationMatrix = matrix;
	RotationMatrix.GetPos().Set(0.0f, 0.0f, 0.0f);
}

void AtomCore::SetMatrix(const LHMatrix& matrix)
{
	const LHPoint& pos = matrix.GetPos();
	LocalPos.Set(pos.X(), pos.Y(), pos.Z());
	Scale = matrix.GetVectorY().GetNorme();
	RotationMatrix = matrix;
	RotationMatrix.ScaleMatrixOnly(1.0f / Scale);
	RotationMatrix.GetPos().Set(0.0f, 0.0f, 0.0f);
}

void AtomCore::SetAngleXYZ(float angle_x, float angle_y, float angle_z)
{
	RotationMatrix.SetRotationX(angle_x);
	RotationMatrix.PostRotateY(angle_y);
	RotationMatrix.PostRotateZ(angle_z);
}

void AtomCore::SetAngleY(float angle)
{
	RotationMatrix.SetRotationY(angle);
}

void AtomCore::SetAngleZ(float angle)
{
	::SetRotationZ(RotationMatrix, angle);
}

void AtomCore::RandomiseOrientation()
{
	SetAngleXYZ(PSysManager::PSysFloatRand(TWO_PI), PSysManager::PSysFloatRand(TWO_PI),
	            PSysManager::PSysFloatRand(TWO_PI));
}

void AtomCore::GetLastGlobalMovement(LHPoint* movement) const
{
	if (DrawPosState == DRAW_POS_STATE_READY)
	{
		*movement = LastDrawPosInfo.Transform.GetPos() - DrawPosInfo.Transform.GetPos();
	}
	else
	{
		*movement = NoParentVelocity;
	}
}

void AtomCore::PostMultTransToTop(LHMatrix* matrix) const
{
	if (Collection != NULL)
	{
		if (GetTransmitsTransform())
		{
			AtomCore* parent = GetParentAtom();
			if (parent != NULL)
			{
				parent->PostMultTransToTop(matrix);
			}
		}
		else
		{
			LHMatrix local;
			CompLocalMatrix(&local);
			matrix->PostMultiply(local);
		}
	}
}

void AtomCore::StopSound(PSysSound* sound)
{
	sound->Core = NULL;
	Sounds.RemoveFromList(sound);
}

PSysSound* AtomCore::GetSoundOfAction(long action)
{
	PSysSound* sound = Sounds.First;
	while (true)
	{
		if (sound == NULL)
		{
			return NULL;
		}
		if (sound->SoundAction.Action == action)
		{
			return sound;
		}
		sound = sound->Links.Next;
	}
}

bool AtomCore::HasActiveSoundOfAction(long action)
{
	bool active = false;
	for (PSysSound* sound = Sounds.First; !active && sound != NULL; sound = sound->Links.Next)
	{
		active = sound->SoundAction.Action == action && sound->IsActive();
	}
	return active;
}

bool AtomCore::HasActiveSound()
{
	bool active = false;
	for (PSysSound* sound = Sounds.First; !active && sound != NULL; sound = sound->Links.Next)
	{
		active = sound->IsActive();
	}
	return active;
}

void AtomCore::StartSound(const PSysSoundAction& action)
{
	if (action.Action == PSYS_SOUND_ACTION_NONE)
	{
		return;
	}
	PSysSoundAction request = action;
	LHPoint         pos;
	CalculateGlobalPos(&pos);
	if (action.AtLandAltitude)
	{
		pos.SetToLandAltitude();
	}
	if (action.UseSurface)
	{
		request.SurfaceType = GSoundMap::GetSurfaceType(MapCoords(pos));
	}
	GPlayer* player = Collection->Manager->GetPlayer();
	if (player != NULL)
	{
		switch (GAlignment::GetDiscreteAlignmentValue(player->GetAlignmentValue()))
		{
		case ALIGNMENT_DEVILISH:
		case ALIGNMENT_EVIL:
			request.Alignment = PSYS_SOUND_ALIGNMENT_EVIL;
			break;
		case ALIGNMENT_BAD:
		case ALIGNMENT_NEUTRAL:
		case ALIGNMENT_NICE:
			request.Alignment = PSYS_SOUND_ALIGNMENT_NEUTRAL;
			break;
		case ALIGNMENT_GOOD:
		case ALIGNMENT_ANGELIC:
			request.Alignment = PSYS_SOUND_ALIGNMENT_GOOD;
			break;
		default:
			break;
		}
	}
	PSysSound* sound = NEW(522) PSysSound(this, request);
	if (sound != NULL)
	{
		Sounds.InsertIntoList(sound);
		if (DrawPosState == DRAW_POS_STATE_NEW)
		{
			LastDrawPosInfo.Transform.SetTranslateOnly(pos);
		}
		float distance = GGame::g_game->GetCamera()->GetDistance(pos);
		if (!request.TravelsAtSpeedOfSound)
		{
			long key[SOUND_KEY_LENGTH] = {request.Level, request.Alignment, 1, request.SurfaceType, request.Action};
			GGlobal::Global.audio->SamplePlayAnimEffect(
				sound, distance, key, 0, GGlobal::Global.audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), true, 0.0f, 0.0f);
		}
		else
		{
			sound->SoundDelay = distance / SpeedOfSound;
		}
	}
}

void AtomCore::StopAllSounds()
{
	while (true)
	{
		PSysSound* sound = Sounds.First;
		if (sound == NULL)
		{
			break;
		}
		sound->Core = NULL;
		Sounds.RemoveFromList(sound);
	}
}

void AtomCollection::OnClearMap() {}

AtomCollection::AtomCollection() : Previous(NULL), Next(NULL)
{
	Init();
}

uint32_t AtomCollection::GetSaveType()
{
	return GAME_THING_TYPE_ATOM_COLLECTION;
}

char* AtomCollection::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

AtomCollection::AtomCollection(AtomCore* parent_atom, PSysManager* manager, long group) : Previous(NULL), Next(NULL)
{
	Init();
	ParentAtom = parent_atom;
	Manager = manager;
	Group = group;
	BirthTime = Manager->GetAge();
	TransmitsTransform = Manager->FileData->Groups[Group].TransformHierarchy;
	if (parent_atom != NULL)
	{
		parent_atom->InsertSubCollection(this);
	}
	for (AtomCore* atom = parent_atom; atom != NULL; atom = atom->GetParentAtom())
	{
		if (atom->GetTransmitsTransform())
		{
			InGlobalCoords = false;
		}
	}
	AddModifiersOfGroup(Group);
}

void AtomCollection::Init()
{
	NumCollections++;
	InterpolateDrawPos = true;
	ParentAtom = NULL;
	Group = -1;
	Manager = NULL;
	Alpha = LH3D_COLOR_OPAQUE;
	ParticleChain = NULL;
	ShouldBeEmitting = true;
	InGlobalCoords = true;
	BirthTime = 0.0f;
	TransmitsTransform = false;
}

AtomCollection::~AtomCollection()
{
	RemoveModifiersOfType(-1);
	while (true)
	{
		AtomCore* atom = Atoms.First;
		if (atom == NULL)
		{
			break;
		}
		DeleteFromAtomList(atom);
	}
	delete ParticleChain;
	while (ModifierData.First != NULL)
	{
		ModifierData.DeleteFromList(ModifierData.First);
	}
	NumCollections--;
}

void AtomCollection::SetParentAtom(AtomCore* parent)
{
	if (ParentAtom != NULL && parent != ParentAtom)
	{
		ParentAtom->SubCollections.RemoveFromList(this);
	}
	if (parent != NULL && parent != ParentAtom)
	{
		parent->InsertSubCollection(this);
	}
	ParentAtom = parent;
}

void AtomCollection::AddModifiersOfGroup(long group)
{
	if (group != -1)
	{
		for (LHLinkedNode<const AtomCollectionModifier*>* node = Manager->FileData->Groups[group].Modifiers.GetStart();
		     node != NULL; node = node->next.Get())
		{
			AddModifier(node->payload);
		}
	}
}

const LHPoint* AtomCollection::GetCurrentParentPos()
{
	if (ParentAtom == NULL)
	{
		return Manager->GetOrigin();
	}
	return &ParentAtom->LocalPos;
}

void AtomCollection::GetCurrentParentPosInLocals(LHPoint* pos)
{
	if (ParentAtom == NULL)
	{
		*pos = *Manager->GetOrigin();
		GlobalToLocal(pos);
		return;
	}
	*pos = ParentAtom->LocalPos;
	ParentAtom->LocalToGlobal(pos);
	GlobalToLocal(pos);
}

void AtomCollection::GetCurrentParentGlobalPos(LHPoint* pos)
{
	*pos = ParentAtom->LocalPos;
	ParentAtom->CalculateGlobalPos(pos);
}

const LHPoint* AtomCollection::GetCurrentParentVel()
{
	if (ParentAtom == NULL)
	{
		return &NoParentVelocity;
	}
	return &ParentAtom->Velocity;
}

void AtomCollection::InsertIntoAtomList(AtomCore* core)
{
	Atoms.InsertIntoList(core);
	Manager->NumAtoms++;
}

void AtomCollection::DeleteFromAtomList(AtomCore* core)
{
	Atoms.RemoveFromList(core);
	delete core;
	Manager->NumAtoms--;
}

void AtomCollection::CommonInitNewAtom(AtomCore* core)
{
	if (core == NULL)
	{
		return;
	}
	core->Collection = this;
	InsertIntoAtomList(core);
	core->Velocity = LHPoint(0.0f, 0.0f, 0.0f);
	core->SetAtomAge(0.0f);
	core->InUse = true;
	if (ParentAtom == NULL)
	{
		core->LocalPos = *Manager->GetOrigin();
	}
	else if (ParentAtom->GetTransmitsTransform())
	{
		core->LocalPos = LHPoint(0.0f, 0.0f, 0.0f);
	}
	else
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		ParentAtom->PostMultTransToTop(&matrix);
		LHPoint pos = matrix.GetPos();
		core->LocalPos = pos;
	}
}

void AtomCollection::InitNewAtom(AtomCore* core, const GJArray<long>& groups)
{
	CommonInitNewAtom(core);
	core->AddSubCollections(groups);
}

long AtomCollection::CountModifiersOfType(long flags)
{
	long count = 0;
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->Flags & flags && node->payload->ReferenceCount != 0)
		{
			count++;
		}
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			count += sub->CountModifiersOfType(flags);
		}
	}
	return count;
}

bool AtomCollection::IsThereAModifierOfType(long flags)
{
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		if (node->payload->Flags & flags)
		{
			return true;
		}
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			if (sub->IsThereAModifierOfType(flags))
			{
				return true;
			}
		}
	}
	return false;
}

void AtomCollection::InitNewAtom(AtomCore* core, long group)
{
	CommonInitNewAtom(core);
	core->AddSubCollection(group);
}

float AtomCollection::GetAge()
{
	if (Manager == NULL)
	{
		return 0.0f;
	}
	return Manager->Age - BirthTime;
}

void AtomCollection::AddModifier(const AtomCollectionModifier* modifier)
{
	if (modifier != NULL)
	{
		Modifiers.Add(modifier);
		modifier->AddReference(this);
	}
}

void AtomCollection::AddModifierToGroup(long group, const AtomCollectionModifier* modifier)
{
	if (group == Group)
	{
		AddModifier(modifier);
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			sub->AddModifierToGroup(group, modifier);
		}
	}
}

void AtomCollection::RecursiveMoveAllGlobalAtomsBy(const LHPoint& offset)
{
	if (IsInGlobalCoords())
	{
		for (GJDoubleLinkList<AtomCore>::Iterator atom(Atoms); !atom.IsFinished(); atom++)
		{
			atom->SetLocalPos(atom->GetLocalPos() + offset);
			for (GJDoubleLinkList<AtomCollection>::Iterator sub(atom->GetSubCollections()); !sub.IsFinished(); sub++)
			{
				sub->RecursiveMoveAllGlobalAtomsBy(offset);
			}
		}
	}
}

void AtomCollection::RemoveModifiersOfType(long flags)
{
	LHLinkedNode<const AtomCollectionModifier*>* next;
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		if (node->payload->Flags & flags)
		{
			node->payload->DeleteReference(this);
			Modifiers.Remove(node->payload);
		}
	}
}

void AtomCollection::RemoveModifiersOfTypeFromGroup(long group, long flags)
{
	if (group == Group)
	{
		RemoveModifiersOfType(flags);
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			sub->RemoveModifiersOfTypeFromGroup(group, flags);
		}
	}
}

void AtomCollection::ApplyModifiers()
{
	LHLinkedNode<const AtomCollectionModifier*>* next;
	for (LHLinkedNode<const AtomCollectionModifier*>* node = Modifiers.GetStart(); node != NULL; node = next)
	{
		const AtomCollectionModifier* modifier = node->payload;
		bool                          keep = modifier->PossiblyModifyAtomCollection(this);
		next = node->next.Get();
		if (!keep || (modifier->RemoveOnCloseDown == true && Manager->IsInState(PSYS_MANAGER_STATE_CLOSE_DOWN)))
		{
			modifier->DeleteReference(this);
			Modifiers.Remove(modifier);
		}
	}
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			sub->ApplyModifiers();
		}
	}
}

void AtomCollection::CalculateDrawPos(const CalculateDrawPosInfo* parent_info)
{
	for (AtomCore* atom = Atoms.First; atom != NULL; atom = atom->Next)
	{
		atom->CalculateDrawPos(parent_info);
	}
}

void AtomCollection::LocalToGlobal(LHPoint* pos) const
{
	if (!InGlobalCoords && ParentAtom != NULL)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		LocalToGlobal(&matrix);
		matrix.TransformPoint(*pos);
	}
}

void AtomCollection::LocalToGlobal(LHMatrix* matrix) const
{
	if (!InGlobalCoords)
	{
		for (AtomCore* atom = ParentAtom; atom != NULL; atom = atom->GetParentAtom())
		{
			if (atom->GetTransmitsTransform())
			{
				LHMatrix local;
				atom->CompLocalMatrix(&local);
				matrix->PostMultiply(local);
			}
		}
	}
}

void AtomCollection::GlobalToLocal(LHMatrix* matrix) const
{
	if (!InGlobalCoords)
	{
		LHMatrix toGlobal;
		toGlobal.SetIdentity();
		for (AtomCore* atom = ParentAtom; atom != NULL; atom = atom->GetParentAtom())
		{
			if (atom->GetTransmitsTransform())
			{
				LHMatrix local;
				atom->CompLocalMatrix(&local);
				toGlobal.PostMultiply(local);
			}
		}
		LHMatrix toLocal;
		toLocal.SetInverse(toGlobal);
		matrix->PostMultiply(toLocal);
	}
}

void AtomCollection::GlobalToLocal(LHPoint* pos) const
{
	if (!InGlobalCoords)
	{
		bool     transformed = false;
		LHMatrix matrix;
		for (AtomCore* atom = ParentAtom; atom != NULL; atom = atom->GetParentAtom())
		{
			if (atom->GetTransmitsTransform())
			{
				LHMatrix local;
				LHMatrix inverse;
				atom->CompLocalMatrix(&local);
				inverse.SetInverse(local);
				if (!transformed)
				{
					matrix.SetIdentity();
					transformed = true;
				}
				matrix.PreMultiply(inverse);
			}
		}
		if (transformed == true)
		{
			matrix.TransformPoint(*pos);
		}
	}
}
