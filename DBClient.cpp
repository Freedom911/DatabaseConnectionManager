/**
 *
 *
 *  @brief - This class is an interface which provide methods for connecting to a database and also to perform operations.
 *           the class is a multiton i.e for a key one object would be there
 *
 *
 */

#include <iostream>
#include "DBClient.h"

namespace SRA
{
	//Static Variables
	std::map<std::string, DBClient*> DBClient::m_dbObjMap;
	std::mutex DBClient::m_globalLock;

	DBClient::DBClient()
	{

	}

	DBClient::~DBClient()
	{
		delete m_dbConnection;
		m_dbConnection = nullptr;

		//Close  Log for Databaase
		SRA::LOG_CLEANUP(m_logFileName);
	}


	//Registers Connection with The given parameters
	void DBClient::RegisterConnection(const std::string& key, const std::string& hostName, const std::string& userName,
		const std::string& pwd, const std::string& schema, const int& port, const bool& reconnect, std::string loggerPath,
		SRA::LOG_LEVEL logLevel, std::string ignorePattern)
	{
		m_globalLock.lock();
		if (m_dbObjMap.find(key) == m_dbObjMap.end())
		{
			m_dbObjMap[key] = new DBClient();

			std::cout << "\n Creating Connection Of type = " << key << "\n";

			if (m_dbObjMap[key]->ConnectDB(hostName, userName, pwd, port, schema, reconnect, loggerPath, logLevel,ignorePattern) == false)
			{
				std::cerr << "Connection Could not be established \n";
			}
			m_dbObjMap[key]->m_key = key;
		}
		else
		{
			std::cerr << "\n ERR Connection Already Registered. Please don't do it \n";
		}
		m_globalLock.unlock();

	}

	DBClient* DBClient::GetInstance(const std::string& key)
	{
		if (m_dbObjMap.find(key) != m_dbObjMap.end())
			return m_dbObjMap[key];

		return nullptr;
	}


	//execute query and store in result mapper
	//should be locked because a same object can be accessing it
	//Returns nullptr if query execution failed or in case of update/delete/insert
	//Returns ResultantInterface if successfull
	//For each type DBResultantInterface would be different which will be casted to its parent on returning i.e upcasting
	//returns Row count no of rows returned
	DBResultantInterface* DBClient::ExecuteQuery(const std::string& query, size_t& rowsCount)
	{
		bool isSuccessful = false;
		rowsCount = 0;
		if (m_dbConnection)
			return m_dbConnection->ExecuteQuery(query, 1, rowsCount, isSuccessful);
		return nullptr;
	}

	//Execute Update Query
	//returns Row count no of rows updated/inserted/deleted and true if query is successful
	bool DBClient::ExecuteUpdateQuery(const std::string& query, size_t& rowsUpdated)
	{
		bool isSuccessful = false;
		rowsUpdated = 0;
		//Resultant returned is null since we cant iterate
		if (m_dbConnection)
			m_dbConnection->ExecuteQuery(query, 2, rowsUpdated, isSuccessful);

		return isSuccessful;
	}


	//Create and Run Prepare statmenet . It will return a resultant pointer
	//casted to Parent resultant Interface. Using this pointer we can get results from get field
	//count rows is the total rows returned
	DBResultantInterface* DBClient::PrepareAndRunSelect(const std::string& query, const std::vector<boost::any>& prepareStatmentValues,
		size_t& countRows)
	{
		bool isSuccessful = false;
		countRows = 0;
		if (m_dbConnection)
			return m_dbConnection->PrepareAndRunQuery(query, prepareStatmentValues, 1, countRows, isSuccessful);
		return nullptr;
	}

	//Run Prepare statmenet that we have created. It will just update /insert/delete rows
	//count rows is the total rows updated/inserted/deleted and returns true if runs successful
	bool DBClient::PrepareAndRunUpdate(const std::string& query, const std::vector<boost::any>& prepareStatmentValues,
		size_t& countUpdatedRows)
	{
		countUpdatedRows = 0;
		bool isSuccessful = false;
		if (m_dbConnection)
			m_dbConnection->PrepareAndRunQuery(query, prepareStatmentValues, 2, countUpdatedRows, isSuccessful);

		return isSuccessful;
	}

	//Returns row count
	size_t DBClient::GetRowCount(DBResultantInterface* resultPtr)
	{
		if (m_dbConnection)
			return m_dbConnection->GetRowCount(resultPtr);
		return 0;
	};


	//Gets Field Data as string
	//Passing Column no and Row no as int
	std::string  DBClient::GetFieldAsString(DBResultantInterface* resultPtr, const int& columnNo, const int& rowNo)
	{
		if (m_dbConnection)
			return m_dbConnection->GetFieldAsString(resultPtr, columnNo, rowNo);
		return "";
	}


	//Gets Field Data as string
	//Passing Column name and Row no as int
	std::string  DBClient::GetFieldAsString(DBResultantInterface* resultPtr, const std::string& columnName, const int& rowNo)
	{
		if (m_dbConnection)
			return m_dbConnection->GetFieldAsString(resultPtr, columnName, rowNo);
		return "";
	}


	//Gets Field Data as vector of string
	void DBClient::GetFields(DBResultantInterface* resultPtr, const int& rowNo, std::vector<std::string> columnsName, std::vector<std::string>& values)
	{
		if (m_dbConnection)
			m_dbConnection->GetFields(resultPtr, rowNo, columnsName, values);
	}

	//Gets Field Data as vector of string
	void DBClient::GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columnsIndex, std::vector<std::string>& values)
	{
		if (m_dbConnection)
			m_dbConnection->GetFields(resultPtr, rowNo, columnsIndex, values);
	}


	void DBClient::CleanUp()
	{
		//this will call correct destructor for the object
		for (auto& it : m_dbObjMap)
			delete it.second;

		m_dbObjMap.clear();

	}

	//Connects a DB to the mentioned parameters
	bool DBClient::ConnectDB(const std::string& hostName, const std::string& userName, const std::string& pwd,
		const int& port, const std::string& schema, const bool& bReconnect,
		const std::string &loggerPath, const SRA::LOG_LEVEL &logLevel,const std::string &ignorePattern)
	{


//#if MYSQL_SUPPORT == 1
#ifdef MYSQL
		m_dbConnection = new MySQLConnection();
//#elif POSTGRESQL_SUPPORT == 1
#elif PSQL
		m_dbConnection = new PostgreSQLConnection();
#elif ORACLE
		m_dbConnection = new OracleConnection();
#endif


		SRA::LOGGER DBloggerObj = nullptr;
		if (!loggerPath.empty())
		{
			DBloggerObj = SRA::LOG_INTIALIZE(loggerPath, logLevel,ignorePattern);
		}
		m_logFileName = loggerPath;
		if (m_dbConnection)
			return m_dbConnection->ConnectDB(hostName, userName, pwd, port, schema, bReconnect, DBloggerObj);
		return false;
	}
}//namespace SRA




