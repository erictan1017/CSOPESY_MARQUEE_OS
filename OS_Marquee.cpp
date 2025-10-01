#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <thread>
#include <chrono>
#include <atomic>
#include <mutex>
#include <iomanip>
#include <queue>

// --- Shared State and Thread Control ---
// Global flag to signal all threads to exit.
std::atomic<bool> is_running{true};
std::atomic<bool> animation{false};
std::atomic<bool> run_once{true};

// Shared state for the keyboard handler and command interpreter.
std::queue<std::string> command_queue;
std::mutex command_queue_mutex;

// The marquee logic thread and display thread share this variable.
std::string marquee_display_buffer = "CSOPESY MARQUEE          ";
std::mutex marquee_to_display_mutex;

int refresh_rate_ms = 200;
int commandCount = 0;

// --- Utility Function ---
// Moves the cursor to a specific (x, y) coordinate on the console.
void gotoxy(int x, int y) {
    std::cout << "\033[" << y << ";" << x << "H";
}

// --- Thread Functions ---
void keyboard_handler_thread_func() {
    std::string command_line;
    while (is_running) {
        std::cout << "Command >> ";
        std::getline(std::cin, command_line);
        if (!command_line.empty()) {
            if (command_line == "exit")
                is_running = false;

            std::unique_lock<std::mutex> lock(command_queue_mutex);
            command_queue.push(command_line);
            commandCount++;
            lock.unlock();
        }
    }
}

void marquee_logic_thread_func(int display_width) {
    while (is_running) {
        // Marquee logic goes here...
        if (animation){
            std::unique_lock<std::mutex> lock(marquee_to_display_mutex);
            std::cout << "\033[s";
            gotoxy(1,1);
            std::cout << marquee_display_buffer;
            std::cout << "\033[0K";

            marquee_display_buffer = marquee_display_buffer.substr(1) + marquee_display_buffer[0];
            std::cout << std::flush;

            std::cout << "\033[u";

            std::cout << "\033[0K";
            lock.unlock();

            std::this_thread::sleep_for(std::chrono::milliseconds(refresh_rate_ms));
        }
    }
}

void display_thread_func() {
    while (is_running) {
        if (run_once){
            std::unique_lock <std::mutex> lock(command_queue_mutex);
            std::cout << "\033[2J\033[1;1H"; 

            std::cout << marquee_display_buffer;

            std::cout << "\nGroup Developers:\n";
            std::cout << "1. Matthew Copon\n";
            std::cout << "2. Chastine Cabatay\n";
            std::cout << "3. Ericson Tan\n";
            std::cout << "4. Joaquin Cardino\n";
            std::cout << "Version: 1.00.11\n\n\n\n\n\n\n\n\n";

            run_once = false;
            lock.unlock();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

// --- Main Function (Command Interpreter Thread) ---
int main() {
    // Start the three worker threads.
    std::thread marquee_logic_thread(marquee_logic_thread_func, 40);
    std::thread display_thread(display_thread_func);
    std::thread keyboard_handler_thread(keyboard_handler_thread_func);

    // Main loop that processes commands from the queue.
    while (is_running) {
        std::string command_line;

        {
            std::unique_lock<std::mutex> lock(command_queue_mutex);
            if (!command_queue.empty()) {
                command_line = command_queue.front();
                command_queue.pop();
            }
        }
        
        if (!command_line.empty()) {
            // Command processing logic goes here...
            if (command_line == "help") {
                gotoxy(1, 8);
                std::cout << "---------------------------------------------------------------------------------------\n";
                std::cout << "\"help\" - displays the commands and its descriptions\n";
                std::cout << "\"start_marquee\" - starts the marquee \"animation\"\n";
                std::cout << "\"stop_marquee\" - stops the marquee \"animation\"\n";
                std::cout << "\"set_text <text>\" - accepts a text input and displays it as a marquee\n";
                std::cout << "\"set_speed <refresh rate in ms>\" - sets the marquee animation refresh in milliseconds\n";
                std::cout << "\"exit\" - terminates the console\n";
                std::cout << "---------------------------------------------------------------------------------------";
                gotoxy(12, 16 + commandCount);
            }
            else if (command_line == "start_marquee") {
                animation = true;
            }
            else if (command_line == "stop_marquee") {
                animation = false;
            }
            else if (command_line.rfind("set_text", 0) == 0) {
                if (command_line.length() < 10){
                    gotoxy(12, 15 + commandCount);
                    std::cout << "No text input.";
                    gotoxy(12, 16 + commandCount);
                }
                else{
                    marquee_display_buffer = command_line.substr(9) + "          ";
                    gotoxy(1, 1);
                    std::cout << "\x1b[2K";
                    std::cout << marquee_display_buffer;
                    gotoxy(12, 16 + commandCount);
                }
            }
            else if (command_line.rfind("set_speed", 0) == 0) {
                if (command_line.length() < 11){
                    gotoxy(12, 15 + commandCount);
                    std::cout << "No numerical input.";
                    std::cout << "\033[0K";
                    gotoxy(12, 16 + commandCount);
                }
                else{
                    try
                    {
                        refresh_rate_ms = std::stod(command_line.substr(10));
                    }
                    catch(const std::exception& e)
                    {
                        gotoxy(12, 15 + commandCount);
                        std::cout << "Invalid input.";
                        std::cout << "\033[0K";
                        gotoxy(12, 16 + commandCount);
                    }
                }
            }
            else {
                gotoxy(12, 15 + commandCount);
                std::cout << "Command not found.";
                gotoxy(12, 16 + commandCount);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    // Join threads to ensure they finish cleanly.
    if (marquee_logic_thread.joinable()) {
        marquee_logic_thread.join();
    }
    if (display_thread.joinable()) {
        display_thread.join();
    }
    if (keyboard_handler_thread.joinable()) {
        keyboard_handler_thread.join();
    }

    return 0;
}
