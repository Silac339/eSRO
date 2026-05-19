/*********************************************************************************
 *
 * This file is part of eSRO.
 *
 * eSRO is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as
 * published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * eSRO is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * Copyright ⓒ 2013  Rafael Dominguez (npcdoom)
 *
 *********************************************************************************/

#ifndef __SLSE_DATABASE_CONNECTION_HPP__
#define __SLSE_DATABASE_CONNECTION_HPP__

#ifdef _WIN32
    #include <windows.h>
    #include <sql.h>
    #include <sqlext.h>
    #include <sqltypes.h>
    #pragma comment(lib, "odbc32.lib")
    #pragma comment(lib, "odbccp32.lib")
#else
    #include <mysql++/mysql++.h>
    #include <mysql++/result.h>
#endif

#include <string>
#include <vector>
#include <map>

namespace SLES {
namespace DB {

#ifdef _WIN32
// SQL Server native client wrapper for Windows
class Connection
{
public:
    Connection();
    Connection(const std::string& db, const std::string& user, const std::string& pass, const std::string& server = "localhost");
    ~Connection();

    void SetConnectionInfo(const std::string& db, const std::string &user, const std::string &pass, const std::string& server = "localhost");
    bool Connect();
    void Disconnect();
    bool IsConnected() const;
    
    // Query execution methods
    bool ExecuteQuery(const std::string& query);
    bool ExecuteNonQuery(const std::string& query);
    
    // Get result as vector of maps (row-based)
    std::vector<std::map<std::string, std::string>> GetResults();
    
    // Prepared statement support
    bool PrepareStatement(const std::string& query);
    bool BindParameter(int paramIndex, const std::string& value);
    bool BindParameter(int paramIndex, int value);
    bool ExecutePrepared();
    
    std::string GetLastError() const;
    SQLHENV GetEnvironment() const { return m_hEnv; }
    SQLHDBC GetConnection() const { return m_hDbc; }

private:
    std::string m_DB;
    std::string m_User;
    std::string m_Pass;
    std::string m_Server;
    
    SQLHENV m_hEnv;
    SQLHDBC m_hDbc;
    SQLHSTMT m_hStmt;
    bool m_connected;
    std::string m_lastError;
};
#else
// MySQL connection for Linux (legacy support)
class Connection
{
public:
    Connection();
    Connection(const std::string& db, const std::string& user, const std::string& pass);
    void SetConnectionInfo(const std::string& db, const std::string &user, const std::string &pass);
    bool Connect();
    mysqlpp::Query query();

protected:
    std::string m_DB;
    std::string m_User;
    std::string m_Pass;
    mysqlpp::Connection m_Conn;
};
#endif

}   }

#endif //__SLSE_DATABASE_CONNECTION_HPP__
