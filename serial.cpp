#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <windows.h>

void initConsoleUtf8() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

class SerialMonitor {
private:
    HANDLE hSerial;
    std::string port;
    DWORD baudRate;
    std::ofstream outputFile;
    std::atomic<bool> running;
    std::string lineBuffer;

public:
    SerialMonitor(const std::string& portName, DWORD baud = 115200)
        : hSerial(INVALID_HANDLE_VALUE), port(portName), baudRate(baud), running(true) {}

    ~SerialMonitor() {
        running = false;
        if (hSerial != INVALID_HANDLE_VALUE) {
            CloseHandle(hSerial);
        }
        if (outputFile.is_open()) {
            if(!lineBuffer.empty()) {
                outputFile << lineBuffer;
            }
            outputFile.close();
        }
    }

    bool openPort() {
        // Open the serial port.
        std::string portPath = "\\\\.\\" + port;
        hSerial = CreateFileA(
            portPath.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);

        if (hSerial == INVALID_HANDLE_VALUE) {
            std::cerr << "无法打开串口: " << port << std::endl;
            return false;
        }

        // Configure serial settings.
        DCB dcbSerialParams = {0};
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
        if (!GetCommState(hSerial, &dcbSerialParams)) {
            std::cerr << "获取串口状态失败" << std::endl;
            return false;
        }

        dcbSerialParams.BaudRate = baudRate;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity = NOPARITY;

        if (!SetCommState(hSerial, &dcbSerialParams)) {
            std::cerr << "设置串口参数失败" << std::endl;
            return false;
        }

        // Configure timeouts.
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 10;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 10;

        if (!SetCommTimeouts(hSerial, &timeouts)) {
            std::cerr << "设置超时失败" << std::endl;
            return false;
        }

        return true;
    }

    bool openOutputFile(const std::string& filename) {
        outputFile.open(filename, std::ios::out | std::ios::app);
        if (!outputFile.is_open()) {
            std::cerr << "无法创建输出文件: " << filename << std::endl;
            return false;
        }

        std::cout << "数据将保存到: " << filename << std::endl;
        return true;
    }

    void stop() {
        running = false;
    }

    void monitor() {
        if (hSerial == INVALID_HANDLE_VALUE) {
            std::cerr << "串口未打开" << std::endl;
            return;
        }

        std::cout << "开始监视串口 " << port << " (" << baudRate << " bps)" << std::endl;
        std::cout << "输入内容并回车即可发送到 ESP32，按 Ctrl+C 退出。" << std::endl;

        char buffer[1024];
        DWORD bytesRead = 0;
        std::string lineAccum;  // 跨 ReadFile 调用的行累积缓冲区

        while (running) {
            if (ReadFile(hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
                buffer[bytesRead] = '\0';
                std::string data(buffer);

                std::cout << data << std::flush;

                if (outputFile.is_open()) {
                    // 将新数据追加到累积缓冲区
                    lineAccum += data;

                    // 逐行处理：只处理以 \r\n 结尾的完整行
                    size_t pos;
                    while ((pos = lineAccum.find('\n')) != std::string::npos) {
                        std::string line = lineAccum.substr(0, pos);
                        // 去掉末尾 \r
                        if (!line.empty() && line.back() == '\r') {
                            line.pop_back();
                        }

                        if (!line.empty()) {
                            bool isMeta = (line[0] == '#');
                            bool isData = (line[0] >= '0' && line[0] <= '9') && line.find(',') != std::string::npos;
                            bool isHeader = (line.find("label,") != std::string::npos);
                            if (isMeta || isData || isHeader) {
                                outputFile << line << "\n";
                            }
                        }

                        lineAccum.erase(0, pos + 1);
                    }
                    outputFile.flush();
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    void inputLoop() {
        std::string command;

        while (running) {
            if (!std::getline(std::cin, command)) {
                stop();
                break;
            }

            if (command == "/quit" || command == "/exit") {
                std::cout << "正在退出串口监视器..." << std::endl;
                stop();
                break;
            }

            if (!command.empty()) {
                sendCommand(command);
            }
        }
    }

    void sendCommand(const std::string& command) {
        if (hSerial == INVALID_HANDLE_VALUE) {
            return;
        }

        std::string cmdWithNewline = command + "\n";
        DWORD bytesWritten = 0;
        if (!WriteFile(hSerial, cmdWithNewline.c_str(), static_cast<DWORD>(cmdWithNewline.length()), &bytesWritten, NULL)) {
            std::cerr << "发送串口命令失败: " << command << std::endl;
        }
    }
};

void listPorts() {
    std::cout << "可用的串口:" << std::endl;
    for (int i = 1; i <= 20; i++) {
        std::string port = "COM" + std::to_string(i);
        std::string portPath = "\\\\.\\" + port;
        HANDLE h = CreateFileA(
            portPath.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
            std::cout << "  " << port << std::endl;
        }
    }
}

int main(int argc, char* argv[]) {
    try {
        initConsoleUtf8();

        listPorts();

        std::string port;
        std::cout << "请输入 ESP32 串口端口号(如 COM3): ";
        std::getline(std::cin, port);

        if (!port.empty() && port.front() == ' ') {
            port.erase(0, 1);
        }
        if (!port.empty() && port.back() == ' ') {
            port.pop_back();
        }

        // 输出目录：优先使用命令行参数，否则使用可执行文件所在目录
        std::string outputDir = ".";
        if (argc > 1) {
            outputDir = argv[1];
        } else {
            // 获取可执行文件所在目录
            char exePath[MAX_PATH];
            GetModuleFileNameA(NULL, exePath, MAX_PATH);
            std::string exeDir(exePath);
            size_t pos = exeDir.find_last_of("\\/");
            if (pos != std::string::npos) {
                outputDir = exeDir.substr(0, pos);
            }
        }

        auto now = std::chrono::system_clock::now();
        auto timeValue = std::chrono::system_clock::to_time_t(now);
        std::string timestamp = std::ctime(&timeValue);
        timestamp.erase(timestamp.find('\n'));

        for (auto& c : timestamp) {
            if (c == ':' || c == ' ') {
                c = '-';
            }
        }
        std::string outputFilename = outputDir + "/myo_data_" + timestamp + ".csv";

        SerialMonitor monitor(port);

        if (!monitor.openPort()) {
            return 1;
        }

        if (!monitor.openOutputFile(outputFilename)) {
            return 1;
        }

        std::thread inputThread(&SerialMonitor::inputLoop, &monitor);
        monitor.monitor();
        inputThread.join();

    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
