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

#include <iostream>
#include <fstream>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <ctime>
#include <cstdlib>

#ifdef _WIN32
    #include <winsock2.h>
    #include <windows.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/types.h>
    #include <sys/stat.h>
    #include <fcntl.h>
    #include <errno.h>
    #include <unistd.h>
    #include <syslog.h>
    #include <signal.h>
#endif

#include "server.hpp"

#define DAEMON "agentd"

#ifdef _WIN32
    #define PID_FILE "agentd.pid"
#else
    #define PID_FILE "/var/run/agentd.pid"
#endif

using namespace std;

#ifdef _WIN32
void signal_handler(int sig)
{
    switch(sig)
    {
    case SIGINT:
        std::cerr << "Received SIGINT signal." << std::endl;
        break;
    case SIGTERM:
        std::cerr << "Received SIGTERM signal." << std::endl;
        break;
    default:
        std::cerr << "Unhandled signal (" << sig << ")" << std::endl;
        break;
    }

    exit(0);
}
#else
void signal_handler (int sig)
{
    switch(sig)
    {
    case SIGHUP:
        syslog(LOG_WARNING,"Received SIGHUP signal.");
        break;
    case SIGTERM:
        syslog(LOG_WARNING,"Received SIGTERM signal.");
        break;
    default:
        syslog(LOG_WARNING,"Unhandled signal (%d) %s",sig,strsignal(sig));
        break;
    }

    exit(0);
}
#endif

void print_usage ()
{
    std::cerr << "Usage: <filename>" << std::endl;
}

bool read_config_file (const std::string &filename, std::map<std::string,std::string> &entries);

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        print_usage();
        return 1;
    }

    std::string filename(argv[1]);

    std::map<std::string,std::string> config_entries;

    if (!read_config_file(filename,config_entries))
        return 1;

#ifdef _WIN32
    // Initialize Winsock on Windows
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        std::cerr << "WSAStartup failed" << std::endl;
        return 1;
    }

    // Windows doesn't support daemonizing in the same way
    int daemonize = 0;
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    std::cout << DAEMON << " starting up" << std::endl;
#else
#if defined DEBUG
    int daemonize = 0;
#else
    int daemonize = 1;
#endif

    signal(SIGHUP,signal_handler);
    signal(SIGTERM,signal_handler);
    signal(SIGINT,signal_handler);
    signal(SIGQUIT,signal_handler);

    syslog(LOG_INFO,"%s daemon starting up",DAEMON);

#if defined DEBUG
    setlogmask(LOG_UPTO(LOG_DEBUG));
    openlog(DAEMON,LOG_CONS | LOG_NDELAY | LOG_PERROR | LOG_PID, LOG_USER);
#else
    setlogmask(LOG_UPTO(LOG_INFO));
    openlog(DAEMON,LOG_CONS,LOG_USER);
#endif

    pid_t pid,sid;

    if (daemonize)
    {
        syslog(LOG_INFO,"starting daemonizing process.");

        //Fork off the parent process

        pid = fork();

        if (pid < 0)
            exit(EXIT_FAILURE);

        //Change the file mode mask
        umask(0);

        sid = setsid();

        if (sid < 0)
             exit(EXIT_FAILURE);

        close(STDIN_FILENO);
        close(STDOUT_FILENO);
        close(STDERR_FILENO);
    }
#endif

    try
    {
        srand((unsigned int)time(NULL));

        Server srv;

        if (!srv.Initialize(config_entries))
        {
#ifdef _WIN32
            std::cerr << "Server Error: " << srv.GetLastError() << std::endl;
#else
            syslog(LOG_WARNING,"Server Error: %s",srv.GetLastError().c_str());
#endif
            return 1;
        }

        srv.ConnectToMaster();
    }
    catch(const std::exception& e)
    {
#ifdef _WIN32
        std::cerr << "Server Exception: " << e.what() << std::endl;
#else
        syslog(LOG_WARNING,"Server Exception: %s",e.what());
#endif
        return 1;
    }
    catch(...)
    {
#ifdef _WIN32
        std::cerr << "Server Unhandled error." << std::endl;
#else
        syslog(LOG_WARNING,"Server Unhandled error.");
#endif
        return 1;
    }

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}

bool read_config_file (const std::string &filename, std::map<std::string,std::string> &entries)
{
    std::ifstream file(filename.c_str());

    if (!file)
    {
        std::cerr << "File " << filename << " dont exists." << std::endl;
        return false;
    }

    size_t i = 0;
    std::string line;

    while (!file.eof())
    {
        std::getline(file,line);

        if (!line.empty())
        {
            ///A LINE BEGGINING WITH A # IS A COMMENT

            if (*line.begin() != '#')
            {
                ///TRIM WHITESPACES
                line.erase(std::remove(line.begin(),line.end(),' '),line.end());

                size_t pos = line.find_first_of('=');

                if (pos == std::string::npos)
                {
                    std::cerr << "Invalid option in line " << i << ", " << line << std::endl;
                    return false;
                }

                entries.insert(std::make_pair(line.substr(0,pos),line.substr(pos+1)));
            }
        }

        ++i;
    }

    return true;
}
