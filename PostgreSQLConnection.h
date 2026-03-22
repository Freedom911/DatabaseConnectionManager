/**
 *
 *
 *  @brief - This class is for connection with Postgresql
 * 
 *
 */

#pragma once
#include <string>
#include <mutex>
#include <vector>
#include "DBConnectionInterface.h"
#include "DBResultantInterface.h"
#include <libpq-fe.h>

namespace SRA
{
	//Class Containing Resultant Data for postgres Result 
	class PostgreSQLResultData :public DBResultantInterface
	{
	public:
		PostgreSQLResultData() {}

		PostgreSQLResultData(PGresult* result) :ResultData(result) {}

		~PostgreSQLResultData()
		{
			if (ResultData)
				PQclear(ResultData);
			ResultData = nullptr;
		}
	private:
		PGresult* ResultData{ nullptr };
		friend class PostgreSQLConnection;

	};


	//Postgresql connection class
	class PostgreSQLConnection :public  DBConnectionInterface
	{
	public:

		PostgreSQLConnection();


		~PostgreSQLConnection();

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


		//Values to be set. Using Boost any to allow any type
		//Returns nullptr if query execution failed or in case of update/delete/insert
		//Returns ResultantInterface if successfull
		//If mode is 1 then it will return a resultant ptr with values
		//if mode is 2 resultant value would be null
		//returns Count -> for selection it is no of rows 
		//returns count -> no of rows updated/updated /delete 
		//return true if successful and false otherwise
		DBResultantInterface* PrepareAndRunQuery(const std::string& query, const std::vector<boost::any>& prepareStatmentValues, const int& mode, size_t& countRows, bool& isSuccessful) override;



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
		//It will auto increment row no as we call this function
		void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columns, std::vector<std::string>& values) override;


		//Gets Field Data as vector of string
		//Passing Columns name 
		//It will auto increment row no as we call this function
		void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<std::string>& columnsName, std::vector<std::string>& values) override;

	private:

		//check Connection Status
		//if connection is not ok then reconnect it 
		bool checkConnection();

		//Runs Query and returns PGResult ptr
		PGresult* RunQueryHelper(const std::string& query);

		//PPrepares execute query with the given vector of parameters values
		std::string formPrepareExecuteQuery(const std::vector<boost::any>& prepareStatmentValues);


		std::mutex* m_queryLock;
		PGconn* m_conn;
		bool m_bReconnect;
		SRA::LOGGER m_dbLoggerObj;


	};
}
