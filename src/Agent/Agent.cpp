#include "Agent.h"
#include "Packer.h"
#include "Transport/TFTPClient.h"

#include "easylogging++.h"
#include <chrono>
#include <format>


Agent::Agent(std::string host, std::string encryptionKey, int timeoutSeconds, uint16_t port)
    : m_tftpClient(std::make_unique<TFTPClient>(host, port))
    , m_host(std::move(host))
    , m_port(port)
    , m_encryptionKey(std::move(encryptionKey))
    , m_timeoutSeconds(timeoutSeconds)
{
    if (m_encryptionKey.empty()) {
        LOG(WARNING) << "Encryption key is empty - packing/unpacking may not work correctly";
    }
    if(m_timeoutSeconds <= 0){
        LOG(WARNING) << "Invalid timeout. Default execution timeout is using:" << kDefaultTimeoutSeconds << " seconds";
        m_timeoutSeconds = kDefaultTimeoutSeconds;
    }
}


Agent::Agent(ITFTPClient* client, std::string encryptionKey)
    : m_tftpClient(client, [](ITFTPClient*) {}) // empty deleter for tests
    , m_host("")
    , m_port(0)
    , m_encryptionKey(std::move(encryptionKey))
    , m_timeoutSeconds(kDefaultTimeoutSeconds)
{
    if (!client) {
        throw std::invalid_argument("TFTP client cannot be null");
    }
    if (m_encryptionKey.empty()) {
        LOG(WARNING) << "Encryption key is empty - packing/unpacking may not work correctly";
    }
}


std::string Agent::GetCommand()
{
    std::vector<BYTE> command;
    ITFTPClient::Status status = m_tftpClient->Get(command, TFTPClient::GetDownloadedDefaultFName());
    
    if (status != ITFTPClient::Status::kSuccess) {
        LOG(ERROR) << "Error while getting command: " << TFTPClient::ErrorDescription(status);
        return "";
    }

    Packer packer(m_encryptionKey);
    std::vector<BYTE> unpacked = packer.Unpack(command);
    std::ostringstream oss;
    for (auto e : unpacked) {
        oss << e;
    }
    return oss.str();
}


bool Agent::SendResult(const CommandResult& result, const std::string& outputFName)
{
    Packer packer(m_encryptionKey);
    std::string plaintext_result = "stdout:\n" + result.std_out + "\nstderr:\n" + result.std_err;
    std::vector<BYTE> data(plaintext_result.begin(), plaintext_result.end());
    std::vector<BYTE> packed_data = packer.Pack(data);

    ITFTPClient::Status status = m_tftpClient->Put(packed_data, outputFName);
    
    if (status != ITFTPClient::Status::kSuccess) {
        LOG(ERROR) << "Error while sending results: " << TFTPClient::ErrorDescription(status);
        return false;
    }
    return true;
}

int Agent::GetDefaultTimeoutSeconds() {
    return kDefaultTimeoutSeconds;
}

std::string Agent::GetCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t_now);
    
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << tm.tm_mday
        << "-"
        << std::setfill('0') << std::setw(2) << (tm.tm_mon + 1)
        << "-"
        << std::setfill('0') << std::setw(2) << (tm.tm_year % 100)
        << "_"
        << std::setfill('0') << std::setw(2) << tm.tm_hour
        << "-"
        << std::setfill('0') << std::setw(2) << tm.tm_min
        << "-"
        << std::setfill('0') << std::setw(2) << tm.tm_sec;
        
    
    return oss.str();
}


void Agent::DoIteration()
{

    std::string command = GetCommand();
    if(command.empty())
    {
        LOG(ERROR) << "Command not found.";
        return;
    }
    // using default timeout
    CommandResult result = Executor::Execute(command, m_timeoutSeconds);
    VLOG(1) << "result.exitStatus: " << Executor::ErrorDescription(result.exitCode);
    VLOG(1) << "result.stdout: " << result.std_out; 
    VLOG(1) << "result.stderr: " << result.std_err; 

    std::string uploadFName = m_uploadFNamePrefix + GetCurrentTime();
    if(SendResult(result, uploadFName))
    {
        LOG(INFO) << "Result was successfuly sent.";
    }
}