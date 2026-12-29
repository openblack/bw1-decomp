#include "MPFEDatabase.h"

#include <stdlib.h> /* For atoi */
#include <string.h> /* For strcpy */
#include <uchar.h>  /* For char16_t, used by LHNetBase.h */

#include "ColourConstants.h"  /* For White */
#include "LandscapeDetails.h" /* For struct LandscapeDetails */
#include "LHNetBase.h"        /* For LHNetBase::Instance */

LHLinkedList<LandscapeDetails*> MPFEDatabase::Landscapes;
DBInfo                          MPFEDatabase::Query;

static float data_0x00D40E60_unused_BW1W120;
static float data_0x00D40EC0_unused_BW1W120;
#if defined(VERSION_BW1W100) || defined(VERSION_BW1W110) || defined(VERSION_BW1WCI)
static float data_0x00DC2088_unused_BW1WCI;
#endif

MPFEDatabase::MPFEDatabase()
{
	Querying = false;
	ProgressPercentage = 0.0f;
}

MPFEDatabase::~MPFEDatabase() {}

void MPFEDatabase::InitFromDisk()
{
	LandscapeDetails::GetFromDisk(&Landscapes);
}

MPFE_DATABASE_RESULT MPFEDatabase::RefreshDatabase()
{
	if (!Querying)
	{
		return MPFE_DATABASE_RESULT_IDLE;
	}

	DBSTATUS status = db_get_status_async(&Query);
	if (status == DBSTATUS_COMPLETE)
	{
		DatabaseComplete();
		return MPFE_DATABASE_RESULT_COMPLETE;
	}
	if (status == DBSTATUS_ERROR)
	{
		DatabaseError();
		return MPFE_DATABASE_RESULT_ERROR;
	}
	if (Query.ResultSize == 0)
	{
		ProgressPercentage = 0.0f;
		return MPFE_DATABASE_RESULT_PENDING;
	}
	ProgressPercentage = Query.RequestSize * (Query.ResultSize / 100.0f);
	return MPFE_DATABASE_RESULT_PENDING;
}

void MPFEDatabase::SaveToDisk()
{
	LandscapeDetails::DumpListToDisk(MPFE_DATABASE_LOCAL_MAPS_PATH, &Landscapes);
}

MPFE_DATABASE_RESULT MPFEDatabase::RepopulateDatabase()
{
	if (db_execute_transaction_async(&Query, "BWMAPS_GETLIST", LHNetBase::Instance.User, NULL) == DBSTATUS_ERROR)
	{
		DatabaseError();
		return MPFE_DATABASE_RESULT_ERROR;
	}
	Querying = true;
	ProgressPercentage = 0.0f;
	return MPFE_DATABASE_RESULT_PENDING;
}

void MPFEDatabase::StopQuerying()
{
	if (Querying)
	{
		Query.Reset();
		Querying = false;
		ProgressPercentage = 0.0f;
	}
}

LandscapeDetails* MPFEDatabase::GetLandscapeDetailsforNumber(unsigned long id)
{
	for (LHLinkedNode<LandscapeDetails*>* node = Landscapes.GetStart(); node != NULL; node = node->next.Get())
	{
		if (node->payload->ID == id)
		{
			return node->payload;
		}
	}
	return NULL;
}

void MPFEDatabase::ParseDatabaseInformation()
{
	Landscapes.DeleteAll();

	unsigned long rows;
	unsigned long columns;
	char**        table;
	db_get_result(&Query, &columns, &rows, &table);
	for (unsigned long row = 0; row < rows; row++)
	{
		LandscapeDetails* details = new LandscapeDetails;
		details->ID = atoi(table[row * columns + MPFE_DATABASE_COLUMN_ID]);
		strcpy(details->Name, table[row * columns + MPFE_DATABASE_COLUMN_NAME]);
		strcpy(details->FileName, table[row * columns + MPFE_DATABASE_COLUMN_FILE_NAME]);
		details->NumTeams = atoi(table[row * columns + MPFE_DATABASE_COLUMN_NUM_TEAMS]);
		strcpy(details->ServerAddress, table[row * columns + MPFE_DATABASE_COLUMN_SERVER_ADDRESS]);
		strcpy(details->ServerPath, table[row * columns + MPFE_DATABASE_COLUMN_SERVER_PATH]);
		details->MapOnDisk = details->AreWeOnDisk(true);
		details->ThumbnailOnDisk = details->AreWeOnDisk(false);
		details->FromDatabase = true;
		Landscapes.AddToLast(details);
	}
	if (rows > 0)
	{
		db_free_data(table);
	}
}

void MPFEDatabase::DatabaseError()
{
	if (Querying)
	{
		Query.Reset();
		Querying = false;
	}
}

void MPFEDatabase::DatabaseComplete()
{
	if (Querying)
	{
		ProgressPercentage = 100.0f;
		ParseDatabaseInformation();
		SaveToDisk();
		Querying = false;
	}
}
