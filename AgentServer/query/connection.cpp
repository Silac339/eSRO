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

#include "connection.hpp"
#include <sstream>

namespace SLES {
namespace DB {

#ifdef _WIN32
// SQL Server ODBC implementation for Windows

Connection::Connection() 
    : m_hEnv(SQL_NULL_HENV), m_hDbc(SQL_NULL_HDBC), m_hStmt(SQL_NULL_HSTMT), m_connected(false)
{
}

Connection::Connection(const std::string& db, const std::string& user, const std::string& pass, const std::string& server)
    : m_DB(db), m_User(user), m_Pass(pass), m_Server(server), 
      m_hEnv(SQL_NULL_HENV), m_hDbc(SQL_NULL_HDBC), m_hStmt(SQL_NULL_HSTMT), m_connected(false)
{
}

Connection::~Connection()
{
    Disconnect();
}

void Connection::SetConnectionInfo(const std::string& db, const std::string& user, const std::string& pass, const std::string& server)
{
    m_DB = db;
    m_User = user;
    m_Pass = pass;
    m_Server = server;
}

bool Connection::Connect()
{
    if (m_connected)
        return true;

    // Allocate environment handle
    if (SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &m_hEnv) != SQL_SUCCESS)
    {
        m_lastError = "Failed to allocate environment handle";
        return false;
    }

    // Set ODBC version to 3.x
    if (SQLSetEnvAttr(m_hEnv, SQL_ATTR_ODBC_VERSION, (void*)SQL_OV_ODBC3, 0) != SQL_SUCCESS)
    {
        m_lastError = "Failed to set ODBC version";
        SQLFreeHandle(SQL_HANDLE_ENV, m_hEnv);
        m_hEnv = SQL_NULL_HENV;
        return false;
    }

    // Allocate connection handle
    if (SQLAllocHandle(SQL_HANDLE_DBC, m_hEnv, &m_hDbc) != SQL_SUCCESS)
    {
        m_lastError = "Failed to allocate connection handle";
        SQLFreeHandle(SQL_HANDLE_ENV, m_hEnv);
        m_hEnv = SQL_NULL_HENV;
        return false;
    }

    // Build connection string for SQL Server
    std::ostringstream connStr;
    connStr << "DRIVER={ODBC Driver 17 for SQL Server};"
            << "SERVER=" << m_Server << ";"
            << "DATABASE=" << m_DB << ";"
            << "UID=" << m_User << ";"
            << "PWD=" << m_Pass << ";";

    // Connect to database
    SQLRETURN ret = SQLDriverConnect(
        m_hDbc,
        NULL,
        (SQLCHAR*)connStr.str().c_str(),
        SQL_NTS,
        NULL,
        0,
        NULL,
        SQL_DRIVER_NOPROMPT);

    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO)
    {
        m_lastError = "Failed to connect to database";
        SQLFreeHandle(SQL_HANDLE_DBC, m_hDbc);
        SQLFreeHandle(SQL_HANDLE_ENV, m_hEnv);
        m_hDbc = SQL_NULL_HDBC;
        m_hEnv = SQL_NULL_HENV;
        return false;
    }

    m_connected = true;
    return true;
}

void Connection::Disconnect()
{
    if (m_hStmt != SQL_NULL_HSTMT)
    {
        SQLFreeHandle(SQL_HANDLE_STMT, m_hStmt);
        m_hStmt = SQL_NULL_HSTMT;
    }

    if (m_hDbc != SQL_NULL_HDBC)
    {
        SQLDisconnect(m_hDbc);
        SQLFreeHandle(SQL_HANDLE_DBC, m_hDbc);
        m_hDbc = SQL_NULL_HDBC;
    }

    if (m_hEnv != SQL_NULL_HENV)
    {
        SQLFreeHandle(SQL_HANDLE_ENV, m_hEnv);
        m_hEnv = SQL_NULL_HENV;
    }

    m_connected = false;
}

bool Connection::IsConnected() const
{
    return m_connected;
}

bool Connection::ExecuteQuery(const std::string& query)
{
    if (!m_connected)
    {
        m_lastError = "Not connected to database";
        return false;
    }

    // Free previous statement if exists
    if (m_hStmt != SQL_NULL_HSTMT)
    {
        SQLFreeHandle(SQL_HANDLE_STMT, m_hStmt);
        m_hStmt = SQL_NULL_HSTMT;
    }

    // Allocate statement handle
    if (SQLAllocHandle(SQL_HANDLE_STMT, m_hDbc, &m_hStmt) != SQL_SUCCESS)
    {
        m_lastError = "Failed to allocate statement handle";
        return false;
    }

    // Execute the query
    SQLRETURN ret = SQLExecDirect(m_hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);
    
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO)
    {
        m_lastError = "Query execution failed";
        return false;
    }

    return true;
}

bool Connection::ExecuteNonQuery(const std::string& query)
{
    return ExecuteQuery(query);
}

std::vector<std::map<std::string, std::string>> Connection::GetResults()
{
    std::vector<std::map<std::string, std::string>> results;

    if (m_hStmt == SQL_NULL_HSTMT)
        return results;

    // Get number of columns
    SQLSMALLINT colCount = 0;
    if (SQLNumResultCols(m_hStmt, &colCount) != SQL_SUCCESS)
        return results;

    // Get column names
    std::vector<std::string> colNames(colCount);
    for (SQLSMALLINT i = 0; i < colCount; ++i)
    {
        SQLCHAR colName[256];
        SQLSMALLINT nameLen;
        if (SQLDescribeCol(m_hStmt, i + 1, colName, sizeof(colName), &nameLen, NULL, NULL, NULL, NULL) == SQL_SUCCESS)
        {
            colNames[i] = reinterpret_cast<char*>(colName);
        }
    }

    // Fetch rows
    while (SQLFetch(m_hStmt) == SQL_SUCCESS)
    {
        std::map<std::string, std::string> row;
        for (SQLSMALLINT i = 0; i < colCount; ++i)
        {
            SQLCHAR value[4096];
            SQLLEN indicator;
            if (SQLGetData(m_hStmt, i + 1, SQL_C_CHAR, value, sizeof(value), &indicator) == SQL_SUCCESS)
            {
                if (indicator == SQL_NULL_DATA)
                    row[colNames[i]] = "";
                else
                    row[colNames[i]] = reinterpret_cast<char*>(value);
            }
        }
        results.push_back(row);
    }

    return results;
}

bool Connection::PrepareStatement(const std::string& query)
{
    if (!m_connected)
    {
        m_lastError = "Not connected to database";
        return false;
    }

    // Free previous statement if exists
    if (m_hStmt != SQL_NULL_HSTMT)
    {
        SQLFreeHandle(SQL_HANDLE_STMT, m_hStmt);
        m_hStmt = SQL_NULL_HSTMT;
    }

    // Allocate statement handle
    if (SQLAllocHandle(SQL_HANDLE_STMT, m_hDbc, &m_hStmt) != SQL_SUCCESS)
    {
        m_lastError = "Failed to allocate statement handle";
        return false;
    }

    // Prepare the statement
    SQLRETURN ret = SQLPrepare(m_hStmt, (SQLCHAR*)query.c_str(), SQL_NTS);
    
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO)
    {
        m_lastError = "Failed to prepare statement";
        return false;
    }

    return true;
}

bool Connection::BindParameter(int paramIndex, const std::string& value)
{
    if (m_hStmt == SQL_NULL_HSTMT)
        return false;

    SQLBindParameter(m_hStmt, paramIndex, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 
                     value.length(), 0, (SQLPOINTER)value.c_str(), 0, NULL);
    return true;
}

bool Connection::BindParameter(int paramIndex, int value)
{
    if (m_hStmt == SQL_NULL_HSTMT)
        return false;

    static int paramValue;
    paramValue = value;
    SQLBindParameter(m_hStmt, paramIndex, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 
                     0, 0, &paramValue, 0, NULL);
    return true;
}

bool Connection::ExecutePrepared()
{
    if (m_hStmt == SQL_NULL_HSTMT)
        return false;

    SQLRETURN ret = SQLExecute(m_hStmt);
    return (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO);
}

std::string Connection::GetLastError() const
{
    return m_lastError;
}

#else
// MySQL implementation for Linux (legacy support)

Connection::Connection()
{}

Connection::Connection (const std::string& db, const std::string& user, const std::string& pass)
    : m_DB(db), m_User(user), m_Pass(pass)
{
}

void Connection::SetConnectionInfo(const std::string& db, const std::string& user, const std::string& pass)
{
    m_DB = db;
    m_User = user;
    m_Pass = pass;
}

bool Connection::Connect ()
{
    return m_Conn.connect(m_DB.c_str(), 0, m_User.c_str(), m_Pass.c_str());
}

mysqlpp::Query Connection::query()
{
    return m_Conn.query();
}

#endif

}   }
