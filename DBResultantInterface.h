/**
 *
 *
 *  @brief - This is an interfce class that has resultant pointer. For postgres connection it will create a postgres resultant
 *           and mysql it will create mysql resultant
 *
 *
 */
#pragma once
namespace SRA
{
	class DBResultantInterface
	{
	public:
		DBResultantInterface() {};
		virtual ~DBResultantInterface() {};
	};
}