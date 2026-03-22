#include <iostream>
#include <string>
#include "MySQLConnection.h"
#include <sstream>

namespace SRA
{
	MySQLConnection::MySQLConnection()
	{
		m_dbLoggerObj = nullptr;
		m_conn = nullptr;
		m_driver = nullptr;
		m_bReconnect = false;
		m_queryLock = new std::mutex();
	}

	MySQLConnection::~MySQLConnection()
	{
		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Closing MySQL Connection Instance");

		if (m_conn)
		{
			m_conn->close();
			delete m_conn;
		}
		m_conn = nullptr;


		delete m_queryLock;
		m_queryLock = nullptr;
	}

	//Try Connecting with the given credentials
	//Returns true if success
	//false otherwise
	bool MySQLConnection::ConnectDB(const std::string& hostName, const std::string& userName,
		const std::string& pwd, const int& port, const std::string& schema,
		const bool& bReconnect, SRA::LOGGER dbLoggerObj)

	{
		m_dbLoggerObj = dbLoggerObj;

		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Connecting to MySQL Server");
		//Conection already There dont use
		if (m_conn)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_DEBUG2, "Connection Already Established. Reusing");
			return true;
		}

		bool status = false;
		try
		{

			//This is crashing with MySQL Libraries. There is some issue with the library itself
			//Commenting and using alternative
#if 0
			std::cout << hostName << " " << userName << " " << pwd << " " << port;
			sql::ConnectOptionsMap connectionProperties;
			connectionProperties["hostName"] = hostName;
			connectionProperties["userName"] = userName;
			connectionProperties["password"] = pwd;
			connectionProperties["port"] = std::to_string(port);
			connectionProperties["OPT_RECONNECT"] = bReconnect;
			connectionProperties["schema"] = schema;
			m_driver = get_driver_instance();
			m_conn = m_driver->connect(connectionProperties);

			
#else
			m_bReconnect = bReconnect;
			//Not Thread Safe
			m_driver = get_driver_instance();


			std::string str = "tcp://" + hostName + ":" + std::to_string(port);
			m_conn = m_driver->connect(str, userName, pwd);
#endif

			if(m_conn == nullptr)
			{
			    SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error In %s While creating Connection", __FUNCTION__);
				return false;
			}

			m_conn->setSchema(schema);

			status = true;
		}
		catch (sql::SQLException ex)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error In %s %s", __FUNCTION__, ex.what());
			status = false;
		}
		catch(...)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error In %s While creating Connection", __FUNCTION__);
			status = false;
		}

		SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_DEBUG3, "Connecting to MySQL Server Established Status = %d", static_cast<int>(status));

		return status;


	}

	//checks and retries connection if not valid
	bool MySQLConnection::checkConnection()
	{

		if (m_conn == nullptr)
			return false;

		bool isConnectionOk = true;
		std::lock_guard<std::mutex> guard(*m_queryLock);
		try
		{
			if (!m_conn->isValid() && m_bReconnect)
			{

				m_conn->reconnect();
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_WARNING, "Warning DB connection Dropped");

				//if Connect not ok then return false
				if (m_conn->isValid() == false)
					isConnectionOk = false;

			}
		}
		catch (sql::SQLException& e)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error In %s %s", __FUNCTION__, e.what());
		}

		return isConnectionOk;
	}

	//Execute Query and Return result in a result Ptr which is casted to void
	//for generic programming
	DBResultantInterface* MySQLConnection::ExecuteQuery(const std::string& query, const int& mode, size_t& rowsCount, bool& isSuccessful)
	{
		isSuccessful = false;
		if (checkConnection() == false)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error While Executing Query. "
				"Connection Not There. Program Should Probably exit");
			return nullptr;
		}
		sql::ResultSet* mySqlResultPtr = nullptr;
		rowsCount = 0;

		try
		{
			//Lock to avoid getting invalid results in thread
			std::lock_guard<std::mutex> guard(*m_queryLock);
			std::unique_ptr<sql::Statement> sqlStm(m_conn->createStatement());
			if (sqlStm == nullptr)
			{
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error While Creating  Statement. ");
				return nullptr;
			}

			//Selection Query
			if (mode == 1)
			{
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Starting Executing Query %s", query.c_str());
				mySqlResultPtr = sqlStm->executeQuery(query.c_str());
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Finished Executing Query %s", query.c_str());
				isSuccessful = true;
				if (mySqlResultPtr)
					rowsCount = mySqlResultPtr->rowsCount();
			}
			else
			{
				//query with no result. like update delete insert
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Starting Executing Query %s", query.c_str());
				rowsCount = sqlStm->executeUpdate(query.c_str());
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Finished Executing Query %s", query.c_str());
				isSuccessful = true;
				//returning null because in case of update/insert/delete there is no point of returning resulant ptr
				return nullptr;

			}

		}
		catch (sql::SQLException& ex)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error In %s %s", __FUNCTION__, ex.what());

			if (mySqlResultPtr)
			{
				delete mySqlResultPtr;
			}


			return nullptr;
		}

		//Creating new poitner on heap
		//Responibility of user to delete this pointer
		//Use Smart Pointer to manage automatically
		MySQLResultData* ResultantPtr = new MySQLResultData(mySqlResultPtr);
		return ResultantPtr;

	}


	DBResultantInterface* MySQLConnection::PrepareAndRunQuery(const std::string& query, const std::vector<boost::any>& prepareStatmentValues,
		const int& mode, size_t& countRows, bool& isSuccessful)
	{
		isSuccessful = false;
		if (checkConnection() == false)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error While Preparing Query. "
				"Connection Not There. Program Should Probably exit");
			return nullptr;
		}
		sql::ResultSet* mySqlResultPtr = nullptr;

		try
		{

			//Lock to avoid getting invalid results in thread
			std::lock_guard<std::mutex> guard(*m_queryLock);
			std::unique_ptr<sql::PreparedStatement> sqlStm(m_conn->prepareStatement(query));

			if (sqlStm == nullptr)
			{
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error While Creating Preparing Statement. ");
				return nullptr;
			}

			std::ostringstream logParam;

			//Try To set Prepare Statment Values based on type
			for (unsigned int index = 0; index < prepareStatmentValues.size(); index++)
			{

				if (prepareStatmentValues[index].type() == typeid(int))
				{
					sqlStm->setInt(index + 1, boost::any_cast<int>(prepareStatmentValues[index]));
					logParam << boost::any_cast<int>(prepareStatmentValues[index]) << ",";
				}
				else if (prepareStatmentValues[index].type() == typeid(float) || prepareStatmentValues[index].type() == typeid(double))
				{
					sqlStm->setDouble(index + 1, boost::any_cast<double>(prepareStatmentValues[index]));
					logParam << boost::any_cast<double>(prepareStatmentValues[index]) << ",";
				}
				else if (prepareStatmentValues[index].type() == typeid(std::string))
				{
					sqlStm->setString(index + 1, boost::any_cast<std::string>(prepareStatmentValues[index]));
					logParam << "'" << boost::any_cast<std::string>(prepareStatmentValues[index]) << "',";
				}
				else //default treat all as strings
				{
					sqlStm->setString(index + 1, boost::any_cast<const char*>(prepareStatmentValues[index]));
					logParam << "'" << boost::any_cast<const char*>(prepareStatmentValues[index]) << "',";
				}
			}

			std::string logParamStr = logParam.str();
			//Selection Query
			if (mode == 1)
			{
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Starting Executing Query %s with Param %s", query.c_str(), logParamStr.c_str());
				mySqlResultPtr = sqlStm->executeQuery();
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Finished Executing Query %s with Param %s", query.c_str(), logParamStr.c_str());
				//Runs without error
				isSuccessful = true;
				if (mySqlResultPtr)
					countRows = mySqlResultPtr->rowsCount();
			}
			else
			{
				//query with no result. like update delete
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Starting Executing Query %s with Param %s", query.c_str(), logParamStr.c_str());
				countRows = sqlStm->executeUpdate();
				SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_INFO, "Finished Executing Query %s with Param %s", query.c_str(), logParamStr.c_str());
				//Runs without error
				isSuccessful = true;
				//Since we dont require resultant pointer
				return nullptr;
			}


		}
		catch (sql::SQLException& ex)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error In %s %s", __FUNCTION__, ex.what());
			if (mySqlResultPtr)
			{
				delete mySqlResultPtr;
			}

			return nullptr;
		}
		catch (...)
		{
			SRA::LOG(m_dbLoggerObj, SRA::LOG_LEVEL::SRA_ERROR, "Fatal Error Unhandled Exception In %s", __FUNCTION__);
			if (mySqlResultPtr)
			{
				delete mySqlResultPtr;
			}
			return nullptr;
		}

		MySQLResultData* ResultantPtr = new MySQLResultData(mySqlResultPtr);
		return ResultantPtr;
	}

	//Returns row count
	size_t MySQLConnection::GetRowCount(DBResultantInterface* resultPtr)
	{

		//Downcasting
		MySQLResultData* ResultantPtr = dynamic_cast<MySQLResultData*>(resultPtr);

		if(resultPtr == nullptr)
			return 0;

		sql::ResultSet* mySqlResultPtr = ResultantPtr->m_resultData;

		if(ResultantPtr->m_resultData == nullptr)
			return 0;

		if (mySqlResultPtr)
			return mySqlResultPtr->rowsCount();
		return 0;

	}

	//Gets Field Data as string
	//Passing Column no.
	//Internally on calling next mysql will increment row
	std::string  MySQLConnection::GetFieldAsString(DBResultantInterface* resultPtr, const int& columnNo, const int& rowNo)
	{
		//Downcasting
		MySQLResultData* ResultantPtr = dynamic_cast<MySQLResultData*>(resultPtr);
		if(ResultantPtr == nullptr)
			return "";
		sql::ResultSet* mySqlResultPtr = ResultantPtr->m_resultData;
		if(mySqlResultPtr == nullptr)
			return "";
		if (mySqlResultPtr && mySqlResultPtr->absolute(rowNo + 1))
		{
			return mySqlResultPtr->getString(columnNo);

		}
		return "";
	}

	//Gets Field Data as string
	//Passing Column name
	std::string  MySQLConnection::GetFieldAsString(DBResultantInterface* resultPtr, const std::string& columnName, const int& rowNo)
	{
		MySQLResultData* ResultantPtr = dynamic_cast<MySQLResultData*>(resultPtr);
		if(ResultantPtr == nullptr)
			return "";
		sql::ResultSet* mySqlResultPtr = ResultantPtr->m_resultData;
		if(mySqlResultPtr == nullptr)
			return "";
		if (mySqlResultPtr)
		{
			return GetFieldAsString(resultPtr, mySqlResultPtr->findColumn(columnName), rowNo);
		}
		return "";
	}

	//Gets Field Data as vector of string
	//Passing Columns index 
	//It will auto increment row no as we call this function
	void MySQLConnection::GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columns, std::vector<std::string>& values)
	{
		values.clear();
		MySQLResultData* ResultantPtr = dynamic_cast<MySQLResultData*>(resultPtr);
		if(ResultantPtr == nullptr)
			return;
		sql::ResultSet* mySqlResultPtr = ResultantPtr->m_resultData;
		if(mySqlResultPtr == nullptr)
			return;
		if (mySqlResultPtr && mySqlResultPtr->absolute(rowNo + 1))
		{
			values.resize(columns.size());

			for (size_t index = 0; index < columns.size(); index++)
				values[index] = mySqlResultPtr->getString(columns[index]);

		}
	}

	//Gets Field Data as vector of string
	//Passing Columns name 
	//It will auto increment row no as we call this function
	void MySQLConnection::GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<std::string>& columnsName,
		std::vector<std::string>& values)
	{
		values.clear();
		MySQLResultData* ResultantPtr = dynamic_cast<MySQLResultData*>(resultPtr);

		if(ResultantPtr == nullptr)
			return;

		sql::ResultSet* mySqlResultPtr = ResultantPtr->m_resultData;

		if(mySqlResultPtr == nullptr)
			return;

		std::vector<int> columnsIndex(columnsName.size(), 0);
		for (size_t index = 0; index < columnsName.size(); index++)
		{
			columnsIndex[index] = (mySqlResultPtr->findColumn(columnsName[index]));
		}

		GetFields(resultPtr, rowNo, columnsIndex, values);

	}

}//namespace SRA
