/**
 * 
 * Test Program For showing Connecting To MySQL Server using connector
 * Also Supported in Postgres Server. 
 * 
 * 
 * 
 */

#include <iostream>
#include <thread>
#include <mutex>
#include <cstring>
#include <boost/any.hpp>

#include "DBClient.h"


std::mutex m_queryLock;



//-------------------------------------------------------------------------------------

void threadSafeOne()
{
	SRA::DBClient* client1 = SRA::DBClient::GetInstance("MonitorConnection");

	if(client1 == nullptr)
		return;



	int i = 0;
	while (i < 10)
	{
		i++;
		int random = rand() % 30;
		std::this_thread::sleep_for(std::chrono::milliseconds(random));

		size_t count;


		std::vector<boost::any> vec;
		std::unique_ptr<SRA::DBResultantInterface> ResultData = std::unique_ptr<SRA::DBResultantInterface>(client1->PrepareAndRunSelect("select distinct rake_id from timetable_journey_details_main", vec, count));

		if(ResultData.get() == nullptr)
			break;


		for (int i = 0; i < client1->GetRowCount(ResultData.get()); i++)
		{
			//get Fields singly 
			std::string str = client1->GetFieldAsString(ResultData.get(), "rake_id", i);

			m_queryLock.lock();
			std::cout << "\n RAKE ID RESULT after sleeping for " << random << " IS From Thread Safe 1 " << str << "\n";
			m_queryLock.unlock();

		}

	}
}

void threadSafeTwo()
{
	SRA::DBClient* client1 = SRA::DBClient::GetInstance("MonitorConnection");

	if(client1 == nullptr)
		return;



	int i = 0;
	while (i < 10) {
		i++;
		int random = rand() % 30;
		std::this_thread::sleep_for(std::chrono::milliseconds(random));

		size_t count;


		std::vector<boost::any> vec;
		std::unique_ptr<SRA::DBResultantInterface> ResultData (client1->PrepareAndRunSelect("select distinct trip_id from timetable_journey_details_main", vec, count));
		if(ResultData.get() == nullptr)
			break;


		for (int i = 0; i < client1->GetRowCount(ResultData.get()); i++)
		{
			//get Fields singly 
			std::string str = client1->GetFieldAsString(ResultData.get(), "trip_id", i);

			m_queryLock.lock();
			std::cout << "\n TRIP ID RESULT after sleeping for " << random << " IS From Thread Safe 2 " << str << "\n";
			m_queryLock.unlock();

		}

	}
}


void SimpleSelect()
{
	std::cout << "\n IN " << __FUNCTION__ << "\n";

	SRA::DBClient* client1 = SRA::DBClient::GetInstance("MonitorConnection");


	if(client1 == nullptr)
		return;


	size_t count;

	//DBResultantInterface stores the resultant Pointer for a particular database
	//Use Unique Ptr to avoid deleting manually
	//Count Stores the total rows returned
	std::unique_ptr<SRA::DBResultantInterface> ResultData (client1->ExecuteQuery("select distinct(rake_id),trip_id from timetable_journey_details_main", count));

	if(ResultData.get() == nullptr)
		return;

	for (int i = 0; i < client1->GetRowCount(ResultData.get()); i++)
	{


		//get Fields singly 
		std::string str = client1->GetFieldAsString(ResultData.get(), "rake_id", i);
		std::cout << "rake_id ID =  " << str << "\n";

		std::vector<std::string>Results;
		//multiple
		client1->GetFields(ResultData.get(), i, std::vector<std::string>{ "trip_id", "rake_id" }, Results);

		std::cout << "Trip id = " << Results[0] << " ,Rake ID = " << Results[1] << "\n";

	}

}

void SimpleUpdate()
{
	std::cout << "\n IN " << __FUNCTION__ << "\n";

	SRA::DBClient* client1 = SRA::DBClient::GetInstance("MonitorConnection");

	if(client1 == nullptr)
		return;

	size_t count;
	//returns true if query is successful
	//in case of create/truncate/drop count will be 0
	bool isQuerySuccessful = client1->ExecuteUpdateQuery("Create table if not exists temp(id int)", count);

	if (isQuerySuccessful)
	{
		client1->ExecuteUpdateQuery("insert into temp values(3),(4),(5)", count);

		std::cout << "\n Total Updated COUNT = " << count << "\n";
	}

}


void PrepareSelect()
{
	std::cout << "\n IN " << __FUNCTION__ << "\n";

	SRA::DBClient* client1 = SRA::DBClient::GetInstance("MonitorConnection");

	if(client1 == nullptr)
		return;

	size_t count;

	//DBResultantInterface stores the resultant Pointer for a particular database
	//Use Unique Ptr to avoid deleting manually
	//Count Stores the total rows returned
	//using boost any to pass any type of variable to be set in statement
	std::vector<boost::any> vec{ "2022-06-01",0 };
	std::unique_ptr<SRA::DBResultantInterface> ResultData = std::unique_ptr<SRA::DBResultantInterface>(client1->PrepareAndRunSelect("select distinct(rake_id),trip_id from timetable_journey_details_main where time_table_date = ? and crew_id = ?", vec, count));

	std::cout << "\n " << __FUNCTION__ << " TOTAL COUNT = " << count << "\n";
	for (int i = 0; i < client1->GetRowCount(ResultData.get()); i++)
	{
		//get Fields singly 
		std::string str = client1->GetFieldAsString(ResultData.get(), "rake_id", i);
		std::cout << "rake_id ID =  " << str << "\n";

		std::vector<std::string>Results;
		//multiple
		client1->GetFields(ResultData.get(), i, std::vector<std::string>{ "trip_id", "rake_id" }, Results);

		std::cout << "Trip id = " << Results[0] << " ,Rake ID = " << Results[1] << "\n";

	}

}

void PrepareUpdate()
{

	std::cout << "\n IN " << __FUNCTION__ << "\n";

	SRA::DBClient* client1 = SRA::DBClient::GetInstance("MonitorConnection");


	if(client1 == nullptr)
		return;


	//Count would be zero in this case
	//isQuerySuccessful return true if query executed without any error
	size_t count;
	bool isQuerySuccessful = client1->ExecuteUpdateQuery("Create table if not exists temp(id int)", count);

	if (isQuerySuccessful)
	{
		std::cout << "\033[;92m";
		std::cout << "\n QUery Successful \n";
	}
	else
	{
		std::cout << "\033[;91m";
		std::cout << "\n QUery un Successful \n";
	}
	std::cout << "\033[0m";

	std::vector<boost::any> vec{ 3 };

	//Count would be the total rows affected
	isQuerySuccessful = client1->PrepareAndRunUpdate("update temp set id = 4 where id > ?", vec, count);
	if (isQuerySuccessful)
	{
		std::cout << "\033[;92m";
		std::cout << "\n " << __FUNCTION__ << " TOTAL COUNT FOR temp = " << count << "\n";
	}
	else
	{
		std::cout << "\033[;91m";
		std::cout << "\n QUery un Successful \n";
	}
	std::cout << "\033[0m";




}

//Functino To Demonstrate threaded access is safe
void ThreadedAccess()
{
	std::cout << "\n SHOWING Threaded Access";
	std::cout << "\n Using DB Functions in threaded access with new manager";

	std::thread t3(threadSafeOne);
	std::thread t4(threadSafeTwo);

	t3.join();
	t4.join();



}


int main()
{

	//1st Step is to register DB Connections
	SRA::DBClient::RegisterConnection("MonitorConnection", "127.0.0.1", "cikms", "Cikms@123", "cikmsdb", 5432, true,"DBQuery.log",SRA::LOG_LEVEL::SRA_INFO,"(Connecting)");
	SRA::DBClient::RegisterConnection("BroadCastConnection", "127.0.0.1", "cikms", "Cikms@123", "cikmsdb", 5432, true, "DBQuery.log", SRA::LOG_LEVEL::SRA_INFO,"(Connecting)");



	//Example To show select query and fetchign results
	SimpleSelect();
	//
	//Example To Show update/insert/delete commands. All works same
	SimpleUpdate();
	//
	//Example to show how to run Prepare select command
	PrepareSelect();
	//
	////Example to show how to run Prepare update command
	PrepareUpdate();
	//
	//Example to show how to show Threaded access
	ThreadedAccess();

	//Finall Cleanup
	SRA::DBClient::CleanUp();

}


