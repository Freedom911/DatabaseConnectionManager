/**
 *
 *
 *  @brief - This class is an interface which provide methods for connecting to a database and also to perform operations.
 *           the class is a multiton i.e for a key one object would be there
 * 
 *
 */

#pragma once
#include <string>
#include <map>
#include <vector>
#include <mutex>
#include "DBConnectionInterface.h"
#if 0
#ifndef MYSQL_SUPPORT
#define MYSQL_SUPPORT  0
#endif

 //Postgresql Support
#ifndef POSTGRESQL_SUPPORT
#define POSTGRESQL_SUPPORT 1
#endif
#endif


#ifdef MYSQL
#include "MySQLConnection.h"
#elif PSQL
#include "PostgreSQLConnection.h"
#endif

#include "LogInitializer.h"


 /**
  *
  * TODO  
  *       4.  What happens if the query is different ? - Solution will create an interface which we use while  running query. means that
  *           from client we will do getReportQuery(ENUM) ->Calls an interface->Forward call to postgres/msql based on implementation
  *       14. Test Every Part Postgresql
  * 
  */


namespace SRA
{
	class DBClient
	{
	public:

		DBClient(const DBClient& obj) = delete;
		DBClient& operator = (const DBClient& obj) = delete;

		//1st step is to register
		//This has to be done once only
		//this is done for creating a connection with the given parameters
		//param[in] key - Key by which connection is registered. For a key only one connection would be made
		//param[in] hostName - hostname
		//param[in] userName - userName of db Connection
		//param[in] pwd - Password
		//param[in] port - port no on which db is running
		//param[in] reconnect - whether to reconnect on disconnecting automatically
		//param[in] Logger Path - Logging File for a connection
		//param[in] Logger Level - Open Log at level
		static void RegisterConnection(const std::string& key, const std::string& hostName, const std::string& userName,
			const std::string& pwd, const std::string& schema, const int& port, const bool& reconnect, std::string loggerPath = "",
			SRA::LOG_LEVEL logLevel = SRA::LOG_LEVEL::SRA_NO_LOG,std::string IgnorePattern = "");

		//After Registering we can use this 
		//We will use this everywhere
		static DBClient* GetInstance(const std::string& key);

		//execute query and store in result mapper
		//should be locked because a same object can be accessing it
		//Returns nullptr if query execution failed or in case of update/delete/insert
		//Returns ResultantInterface if successfull
		//For each type DBResultantInterface would be different which will be casted to its parent on returning i.e upcasting
		//returns Row count no of rows returned
		DBResultantInterface* ExecuteQuery(const std::string& query, size_t& rowsCount);

		//Execute Update Query  It will true if success false otherwise
	   //returns Row count no of rows updated/inserted/deleted
		bool ExecuteUpdateQuery(const std::string& query, size_t& rowsUpdated);


		//Create and Run Prepare statmenet . It will return a resultant pointer
		//casted to Parent resultant Interface. Using this pointer we can get results from get field
		//count rows is the total rows returned
		DBResultantInterface* PrepareAndRunSelect(const std::string& query, const std::vector<boost::any>& prepareStatmentValues, size_t& countRows);

		///Create and Run Prepare for update/create/drop/truncate statmenet . It will true if success false otherwise
		//param[in] - vector of parameters that is replaced with ? in prepare statment
		//param[in] - count rows is the total rows updated/inserted/deleted
		bool PrepareAndRunUpdate(const std::string& query, const std::vector<boost::any>& prepareStatmentValues,
			size_t& countUpdatedRows);

		//Returns row count
		size_t GetRowCount(DBResultantInterface* resultPtr);

		//Gets Field Data as string
		//Passing Column no and Row no as int
		std::string  GetFieldAsString(DBResultantInterface* resultPtr, const int& columnNo, const int& rowNo);


		//Gets Field Data as string
		//Passing Column name and Row no as int
		std::string  GetFieldAsString(DBResultantInterface* resultPtr, const std::string& columnName, const int& rowNo);


		//Gets Field Data as vector of string
		void GetFields(DBResultantInterface* resultPtr, const int& rowNo, std::vector<std::string> columnsName, std::vector<std::string>& values);

		//Gets Field Data as vector of string
		void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columnsIndex, std::vector<std::string>& values);

		//Closes and Cleans up connection
		static void CleanUp();


	private:
		DBClient();

		~DBClient();


		//Connects a DB to the mentioned parameters
		bool ConnectDB(const std::string& hostName, const std::string& userName,
			const std::string& pwd, const int& port, const std::string& schema,
			const bool& bReconnect, const std::string &loggerPath,
			const SRA::LOG_LEVEL &logLevel, const std::string &ignorePattern);

		DBConnectionInterface* m_dbConnection{ nullptr };
		static std::map<std::string, DBClient*> m_dbObjMap;
		static std::mutex m_globalLock;
		std::string m_key;
		std::string m_logFileName;

	};
}



