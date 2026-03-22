/**
 *
 *
 *  @brief - This class is an interface which provide methods for connecting to a database and also to perform operations
 *           To add new database type inherit this class
 *
 * 
 */

#pragma once
#include <vector>
#include <boost/any.hpp>
#include "DBResultantInterface.h"
#include "LogInitializer.h"

namespace SRA
{
    class DBConnectionInterface
    {
    public:

        DBConnectionInterface()
        {

        }

        virtual ~DBConnectionInterface()
        {

        }

        //Connects a DB to the mentioned parameters
        //if Already Connected then it will disconnect
        virtual bool ConnectDB(const std::string& hostName, const std::string& userName,
            const std::string& pwd, const int& port, const std::string& schema,
            const bool& bReconnect, SRA::LOGGER DBloggerObj) = 0;



        //execute query and store in result mapper
        //should be locked because a same object can be accessing it
        //Returns nullptr if query execution failed or in case of update/delete/insert
        //Returns ResultantInterface if successfull
        //For each type DBResultantInterface would be different which will be casted to its parent on returning i.e upcasting
        //returns Row count no of rows returned
        //also returns if query is ssuccessful
        //for select quer it is 1
        //for update/insert/delete it is 2
        virtual DBResultantInterface* ExecuteQuery(const std::string& query, const int& mode, size_t& count, bool& isSuccessful) = 0;


        //Prepares Query For Running
        //Passsing query and the parameters that needs be set
        //Values to be set. Using Boost any to allow any type
        //Returns nullptr if query execution failed or in case of update/delete/insert
        //Returns ResultantInterface if successfull
        //If mode is 1 then it will return a resultant ptr with values
        //if mode is 2 resultant value would be null
        //returns Count -> for selection it is no of rows 
        //returns count -> no of rows updated/updated /delete 
        //return if query executed without any error
        virtual DBResultantInterface* PrepareAndRunQuery(const std::string& query, const std::vector<boost::any>& prepareStatmentValues, const int& mode, size_t& countRows, bool& isSuccessful) = 0;


        //Returns row count
        virtual size_t GetRowCount(DBResultantInterface* resultPtr) = 0;


        //Gets Field Data as string
        //Passing Column no
        virtual std::string  GetFieldAsString(DBResultantInterface* resultPtr, const int& columnNo, const int& rowNo) = 0;


        //Gets Field Data as string
        //Passing Column name
        virtual std::string  GetFieldAsString(DBResultantInterface* resultPtr, const std::string& columnName, const int& rowNo) = 0;


        //Gets Field Data as vector of string
        //Passing Columns index 
        virtual void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<int>& columns, std::vector<std::string>& values) = 0;


        //Gets Field Data as vector of string
        //Passing Columns name 
        virtual void GetFields(DBResultantInterface* resultPtr, const int& rowNo, const std::vector<std::string>& columnsName, std::vector<std::string>& values) = 0;

    };
}