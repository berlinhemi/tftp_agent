
#include "Agent/Agent.h"
#include "Agent/ArgParser.h"
#include "Agent/Packer.h"
#include "Transport/TFTPClient.h"

#include <algorithm>
#include <chrono>
#include <format>
#include <sstream>
#include <string>

#include "easylogging++.h"
#include "easylogging++.cc"

// Define it only once in project
INITIALIZE_EASYLOGGINGPP 

static void ShowHelp(const std::string program_name)
{
    std::cout << format("\nTFTP Agent\n"
        "Usage:   {0} -h HOST -t timeout [-f FNAME] [-v]\n"
        "\t-h: hostname. TFTP server with tasks\n"
        "\t-t: timeout (optional). Max time for task execution in seconds. Default 600 sec (10 min)\n"
        "\t-f: filename (optional). Default filename for getting tasks is 'input'\n"
        "\t-v: verbose mode (optional). Enables debug logging\n"
        "Examples:\n"
        "\t{0} -h 192.168.1.104 -f command.dat\n"
        "\t{0} -h server.com -t 100 -v\n"
        , program_name);
}

static void ConfigureLogger(bool verbose = false)
{
    el::Configurations defaul_conf;
    defaul_conf.setToDefault();
    defaul_conf.set(el::Level::Info,  el::ConfigurationType::Enabled, "true");
    defaul_conf.set(el::Level::Debug, el::ConfigurationType::Enabled,
                     verbose ? "true" : "false");

    el::Loggers::reconfigureLogger("default", defaul_conf);
    el::Loggers::reconfigureLogger("default", el::ConfigurationType::Format,
                                   verbose ? "[%level] [%datetime] %msg"
                                           : "[%level] %msg");
    el::Loggers::reconfigureLogger("default", el::ConfigurationType::ToFile, "false");
}


int main(int argc, char **argv)
{

    START_EASYLOGGINGPP(argc, argv);
    ArgParser arg_parser(argc, argv);

    if (argc == 1 || arg_parser.cmdOptionExists("--help")) {
        ShowHelp(argv[0]);
        return 1;
    }

    const bool verbose = arg_parser.cmdOptionExists("-v");
    ConfigureLogger(verbose);
    if(argc == 1)
        ShowHelp(argv[0]);

    
    if(!arg_parser.cmdOptionExists("-h")){
        LOG(ERROR) << "Option -h not found";
        return -1;
    }

    if (verbose) {
        LOG(DEBUG) << "Verbose mode enabled";
    }
    
    const uint16_t port = 69;
    std::string host = arg_parser.getCmdOption("-h");

    std::string fname;
    
    if(arg_parser.cmdOptionExists("-f")){
        fname = arg_parser.getCmdOption("-f");
    }
    else{
        LOG(INFO) << "Using default command file name to download: " << TFTPClient::GetDownloadedDefaultFName();
    }

    int execution_timeout = 0;
    if(arg_parser.cmdOptionExists("-t")){
        execution_timeout = std::stoi(arg_parser.getCmdOption("-t"));
    }
    
    LOG(INFO) << std::format("Start TFTP Client {}:{}", host.c_str(), port);

    Agent agent(host, "secret", execution_timeout);

    // may be add DoIteration cycle. But what do with same command name (input)
    agent.DoIteration();
    
    return 0;
}
