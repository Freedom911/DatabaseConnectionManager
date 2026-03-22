/**
 *
 *  @brief - This class is for connectin with Oracle Database
 * 
 */

#pragma once

//C++ Standard Classes
#include <string>
#include <mutex>
#include <vector>

//Oracle Libraries
#include <occi.h>

//Db Local Classes
#include "DBConnectionInterface.h"
#include "DBResultantInterface.h"

using namespace oracle::occi;

//Class containing Resultant POinter of Oracle
namespace SRA
{
	class OracleResultData :public DBResultantInterface
	{
	public:
		OracleResultData(sql::Connection* conn,sql::Statement*st,sql::ResultSet* ResultData) :
			m_resultData(ResultData),m_conn(conn),m_st(st)
		{

		}
		~OracleResultData()
		{
		  if(m_st && m_conn)
		  {
            m_st->closeResultSet(m_resultData);
			m_conn->terminateStatement(m_st);
		  }
		  m_st = nullptr;
		  m_resultData = nullptr;
		}

	private:
		sql::Connection* m_conn{ nullptr };
		sql::Statement* m_st{ nullptr };
		sql::ResultSet* m_resultData{ nullptr };

		friend class OracleConnection;
	};


	class OracleConnection :public  DBConnectionInterface
	{
	public:

		OracleConnection();

		~OracleConnection();

		//Connects a DB to the mentioned parameters
		//if Already Connected then it will disconnect
		bool ConnectDB(const std::string& hostName, const std::string& userName,
			const std::string& pwd, const int& port, const std::string& schema,
			const bool& bReconnect, SRA::LOGGER DBloggerObj) override;


		//execute query and store in result mapper
		//should be locked because a same object can be accessing it
		//Returns nullptr if query execution failed or in case of update/delete/insert
		//Returns ResultantInterface if successfull
		//For each type DBResultantInterface would be different which will be casted to its parent on returning i.e upcasting
		//returns Row count no of rows returned
		//for select quer it is 1
		//for update/insert/delete it is 2
		DBResultantInterface* ExecuteQuery(const std::string& query, const int& mode, size_t& count, bool& isSuccessful) override;


		//Prepares Query For Running
		//Passsing query and the parameters that needs be set
		//Values to be set. Using Boost any to allow any type
		//Returns nullptr if query execution failed or in case of update/delete/insert
		//Returns ResultantInterface if successfull
		//If mode is 1 then it will return a resultant ptr with values
		//if mode is 2 resultant value would be null
		//returns Count -> for selection it is no of rows 
		//returns count -> no of rows updated/updated /delete 
		DBResultantInterface* PrepareAndRunQuery(const std::string& query, 
		                                         const std::vector<boost::any>& prepareStatmentValues, 
												 const int& mode, size_t& countRows, bool& isSuccessful) override;

		//Returns row count
		size_t GetRowCount(DBResultantInterface* resultPtr) override;


		//Gets Field Data as string
		//Passing Column no. It will auto increment row as we call this function
		std::string  GetFieldAsString(DBResultantInterface* resultPtr, const int& columnNo, const int& rowNo) override;


		//Gets Field Data as string
		//Passing Column name
		std::string  GetFieldAsString(DBResultantInterface* resultPtr, const std::string& columnName, const int& rowNo) override;


		//Gets Field Data as vector of string
		//Passing Columns index 
		void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columns, std::vector<std::string>& values);


		//Gets Field Data as vector of string
		//Passing Columns name 
		void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<std::string>& columnsName, std::vector<std::string>& values);

	private:

		//Checks status of connection and retries once if reconnect ooption is selected
		//initially
		//returns true if connection is ok
		//returns false if connection is not valid
		bool checkConnection();

		Environment* m_env;
		sql::Connection* m_conn;
		std::mutex* m_queryLock;
		bool m_bReconnect;
		SRA::LOGGER m_dbLoggerObj;


	};
}


