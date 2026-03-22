#include <iostream>
#include <string>
#include <sstream>
#include <libpq-fe.h>
#include "PostgreSQLConnection.h"


namespace SRA
{
	PostgreSQLConnection::PostgreSQLConnection()
	{
		m_dbLoggerObj = nullptr;
		m_conn = nullptr;
		m_queryLock = new std::mutex();
		m_bReconnect = false;
	}


	PostgreSQLConnection::~PostgreSQLConnection()
	{
		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Closing PostgreSQL connection");
		if (m_queryLock)
		{
			m_queryLock->unlock();
		}

		if (m_conn)
		{
			PQfinish(m_conn);
		}
		m_conn = nullptr;

		delete m_queryLock;
		m_queryLock = nullptr;
	}


	bool PostgreSQLConnection::ConnectDB(const std::string& hostName, const std::string& userName,
		const std::string& pwd, const int& port, const std::string& schema,
		const bool& bReconnect, SRA::LOGGER dbLoggerObj)

	{
    m_dbLoggerObj = dbLoggerObj;
		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Connecting to Postgresql Server");
		bool status = false;

		if (m_conn != nullptr)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_DEBUG2, "Connection Already Established. Reusing");
			return true;
		}

		m_bReconnect = bReconnect;
		std::ostringstream out;
		out << port;

		m_conn = PQsetdbLogin(hostName.c_str(), out.str().c_str(), nullptr, nullptr, schema.c_str(), userName.c_str(), pwd.c_str());

		if (PQstatus(m_conn) != CONNECTION_OK)
		{
			std::cerr << "\nConnection Not Established Please check" << PQerrorMessage(m_conn) << "\n";
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Connection Cannot be established to %s.", hostName.c_str());

			PQfinish(m_conn);
			m_conn = nullptr;

			return false;
		}

    status = true;
		if (m_conn)
		{
			PQsetnonblocking(m_conn, 1);
		}

		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_DEBUG3, "Connecting to Postgresql Server Established Status = %d", static_cast<int>(status));
		return status;

	}

	//Checks Connection and Try to reconnect
	bool PostgreSQLConnection::checkConnection()
	{
		if (m_conn == nullptr)
			return false;

		std::lock_guard<std::mutex> guard(*m_queryLock);

		bool isConnectionOk = true;
		if ((PQstatus(m_conn) != CONNECTION_OK))
		{

			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_WARNING, "Warning Connection Dropped");

			//No Need To Reconnect
			if (m_bReconnect == false)
				return false;

			//Try Reconnecting One More time
			PQreset(m_conn);

			//if Connect not ok then return false
			if (PQstatus(m_conn) != CONNECTION_OK)
				return false;

		}
		return isConnectionOk;
	}

	//Runs Query and returns PGresult pointer 
	//null if any error occurs
	PGresult* PostgreSQLConnection::RunQueryHelper(const std::string& query)
	{
		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Starting Executing Query %s", query.c_str());
		PGresult* ResultPtr = PQexec(m_conn, query.c_str());
		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Starting Executing Query %s", query.c_str());

		if (ResultPtr == nullptr)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Error while executing %s", query.c_str());
			return nullptr;
		}

		//Check if any error comes then reset the resultant ptr and return nullptr
		if (strcmp(PQresultErrorMessage(ResultPtr), "") == 0 &&
			PQresultStatus(ResultPtr) != PGRES_FATAL_ERROR &&
			PQresultStatus(ResultPtr) != PGRES_BAD_RESPONSE)
		{

			//execujte successfully
			return ResultPtr;
		}
		else
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Error while executing %s %s", query.c_str(), PQresultErrorMessage(ResultPtr));
			PQclear(ResultPtr);
			ResultPtr = nullptr;
			return nullptr;
		}
	}

	DBResultantInterface* PostgreSQLConnection::ExecuteQuery(const std::string& query, const int& mode, size_t& countRows, bool& isSuccessful)
	{
    isSuccessful = false;
		//Try Reconnecting
		if (checkConnection() == false)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error While Executing Query. "
				"Connection Not There. Program Should Probably exit");
			return nullptr;
		}

		std::lock_guard<std::mutex> guard(*m_queryLock);

		PGresult* ResultPtr = RunQueryHelper(query);
		if (ResultPtr)
		{
			//Mode is For Selection and command that returns rows
			if (mode == 1)
				countRows = PQntuples(ResultPtr);
			else
				countRows = atoi(PQcmdTuples(ResultPtr));
    
      isSuccessful = true;

			PostgreSQLResultData* resultantData = new PostgreSQLResultData(ResultPtr);
			return resultantData;
		}

		return nullptr;


	}

	//Creates query for exeucting prepared statement
	std::string PostgreSQLConnection::formPrepareExecuteQuery(const std::vector<boost::any>& prepareStatmentValues)
	{
		std::ostringstream out;
		out << "EXECUTE preparedStName";



		//Try To set Prepare Statment Values based on type
		for (unsigned int index = 0; index < prepareStatmentValues.size(); index++)
		{
			if (index == 0)
				out << "(";


			if (prepareStatmentValues[index].type() == typeid(int))
			{
				out << boost::any_cast<int>(prepareStatmentValues[index]);
			}
			else if (prepareStatmentValues[index].type() == typeid(float) || prepareStatmentValues[index].type() == typeid(double))
			{
				out << boost::any_cast<double>(prepareStatmentValues[index]);
			}
			else if (prepareStatmentValues[index].type() == typeid(std::string))
			{
				out << "'" << boost::any_cast<std::string>(prepareStatmentValues[index]) << "'";
			}
			else //default treat all as strings
			{
				out << "'" << boost::any_cast<std::string>(prepareStatmentValues[index]) << "'";
			}

			if (index + 1 == prepareStatmentValues.size())
				out << ")";
			else
				out << ",";

		}

		return  out.str();


	}

	//Prepares and run query with the given parameters
	DBResultantInterface* PostgreSQLConnection::PrepareAndRunQuery(const std::string& query, const std::vector<boost::any>& prepareStatmentValues, const int& mode, size_t& countRows, bool& isSuccessful)
	{

    isSuccessful = false;
		//Try Reconnecting
		if (checkConnection() == false)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error While Executing Query. "
				"Connection Not There. Program Should Probably exit");
			return nullptr;
		}

		std::string prepQuery = "PREPARE name AS " + query;

		std::lock_guard<std::mutex> guard(*m_queryLock);
		PGresult* ResultPtr = RunQueryHelper(prepQuery);

		//Check if any error comes then reset the resultant ptr and return nullptr
		//Success means we have successfully regiestered prepare statement
		if (ResultPtr)
		{
			//Clear Prepare statement result since we dont need that
			PQclear(ResultPtr);

			//Create execute Prepare Query,run and return result
			std::string executePlanSt = formPrepareExecuteQuery(prepareStatmentValues);

			PGresult* ExecuteResultPtr = RunQueryHelper(executePlanSt);

			//Check if any error comes then reset the resultant ptr and return nullptr
			if (ExecuteResultPtr)
			{

				//Mode is For Selection and command that returns rows
				if (mode == 1)
					countRows = PQntuples(ExecuteResultPtr);
				else
					countRows = atoi(PQcmdTuples(ExecuteResultPtr));
          
         isSuccessful = true;
			}
			else
			{
				return nullptr;
			}

			PostgreSQLResultData* resultantData = new PostgreSQLResultData(ExecuteResultPtr);
			return resultantData;

		}

		return nullptr;
	}


	//Returns row count
	size_t PostgreSQLConnection::GetRowCount(DBResultantInterface* resultPtr)
	{
		PostgreSQLResultData* ResultantPtr = dynamic_cast<PostgreSQLResultData*>(resultPtr);

		if (ResultantPtr == nullptr || ResultantPtr->ResultData == nullptr)
			return 0;


		PGresult* psqlResultData = ResultantPtr->ResultData;
		if (psqlResultData)
			return PQntuples(psqlResultData);

		return 0;
	}


	//Gets Field Data as string
	//Passing Column no and Row no as int
	std::string  PostgreSQLConnection::GetFieldAsString(DBResultantInterface* resultPtr, const int& columnNo, const int& rowNo)
	{

		//Downcasting
		PostgreSQLResultData* ResultantPtr = dynamic_cast<PostgreSQLResultData*>(resultPtr);

		if (ResultantPtr == nullptr || ResultantPtr->ResultData == nullptr)
			return "";

		PGresult* psqlResultData = ResultantPtr->ResultData;
		if (psqlResultData)
			return PQgetvalue(psqlResultData, rowNo, columnNo);

		return "";
	}


	//Gets Field Data as string
	//Passing Column name and Row no as int
	std::string  PostgreSQLConnection::GetFieldAsString(DBResultantInterface* resultPtr, const std::string& columnName, const int& rowNo)
	{

		PostgreSQLResultData* ResultantPtr = dynamic_cast<PostgreSQLResultData*>(resultPtr);

		if (ResultantPtr == nullptr || ResultantPtr->ResultData == nullptr)
			return 0;

		PGresult* psqlResultData = ResultantPtr->ResultData;
		if (psqlResultData)
		{
			int columnNo = PQfnumber(psqlResultData, columnName.c_str());
			return PQgetvalue(psqlResultData, rowNo, columnNo);
		}

		return "";
	}


	//Gets Field Data as vector of string
	//Passing Columns index 
	void PostgreSQLConnection::GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columns, std::vector<std::string>& values)
	{
		values.clear();

		PostgreSQLResultData* ResultantPtr = dynamic_cast<PostgreSQLResultData*>(resultPtr);
		if (ResultantPtr == nullptr || ResultantPtr->ResultData == nullptr)
			return;

		PGresult* psqlResultData = ResultantPtr->ResultData;
		if (psqlResultData)
		{
			for (auto& elem : columns)
			{
				values.push_back(PQgetvalue(psqlResultData, rowNo, elem));
			}
		}

	}

	//Gets Field Data as vector of string
	//Passing Columns name 
	//It will auto increment row no as we call this function
	void PostgreSQLConnection::GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<std::string>& columnsName, std::vector<std::string>& values)
	{
		values.clear();
		PostgreSQLResultData* ResultantPtr = dynamic_cast<PostgreSQLResultData*>(resultPtr);

		if (ResultantPtr == nullptr || ResultantPtr->ResultData == nullptr)
			return;

		PGresult* psqlResultData = ResultantPtr->ResultData;
		if (psqlResultData)
		{
			for (auto& elem : columnsName)
			{
				int columnNo = PQfnumber(psqlResultData, elem.c_str());

				values.push_back(PQgetvalue(psqlResultData, rowNo, columnNo));
			}
		}

	}
}
