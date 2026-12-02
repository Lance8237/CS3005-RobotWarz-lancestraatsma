#include "Arena.h"
#include <iomanip>
#include <filesystem> //find robot files in directory
#include <dlfcn.h> //load shared libs
#include <cstdlib> 
#include <ctime>

Arena::Arena(int rows, int cols) {
    m_rows = rows;
    m_cols = cols;
    m_round = 0;

    m_board.resize(m_rows, std::vector<char>(m_cols, '.'));
}

void Arena::runGame() {
    std::cout << "Welcome to RobotWarz!" << std::endl;
    std::cout << "Arena size: " << m_rows << " x " << m_cols << std::endl;

    loadRobots();

    std::cout << "Robots loaded: " << m_robots.size() << std::endl;

    placeRobots();
    placeObstacles();

    for (RobotBase* robot : m_robots) {
        std::cout << robot->print_stats() << std::endl;
    }

    displayBoard();
}

void Arena::displayBoard() {
    std::cout << "    ";

    for (int col = 0; col < m_cols; col++) {
        std::cout << std::setw(3) << col;
    }

    std::cout << std::endl;

    for (int row = 0; row < m_rows; row++) {
        std::cout << std::setw(3) << row << " ";

        for (int col = 0; col < m_cols; col++) {
            std::cout << std::setw(3) << m_board[row][col];
        }

        std::cout << std::endl;
    }
}

bool Arena::isValidPosition(int row, int col) {
    return row >= 0 && row < m_rows && col >= 0 && col < m_cols;
}

RobotBase* Arena::loadRobot(const std::string& shared_lib, void*& handle) 
{
    //load the shared library
    handle = dlopen(shared_lib.c_str(), RTLD_LAZY);
    if (!handle) 
    {
        std::cerr << "Failed to load " << shared_lib << std::endl;
        return nullptr;
    }

    // Locate the create function to create the robot and 'assign' the function to this 'create_robot' function.
    // RobotFactory is a function pointer type 'typedef'ed in RobotBase.h
    RobotFactory create_robot = (RobotFactory)dlsym(handle, "create_robot");
    if (!create_robot) 
    {
        std::cerr << "Failed to find create_robot" << std::endl;
        dlclose(handle);
        handle = nullptr;
        return nullptr;
    }

    // Instantiate the robot - it will need to be deleted later. This actually calls the function that exists
    // in the ROBOT code! Cool huh! It's in the bottom of the Robot where it says extern "C"
    RobotBase* robot = create_robot();
    if (!robot) 
    {
        std::cerr << "Failed to create robot" << std::endl;
        dlclose(handle);
        handle = nullptr;
        return nullptr;
    }

    return robot;
}

void Arena::loadRobots() {
    for (const auto& entry : std::filesystem::directory_iterator(".")) {
        if (!entry.is_regular_file()) {
            continue;
        }

        std::string filename = entry.path().filename().string();

        if (filename.substr(0, 6) == "Robot_" && entry.path().extension() == ".cpp") {
            std::string name = entry.path().stem().string();
            std::string shared_lib = "lib" + name + ".so";

            std::string compile_cmd = 
                "g++ -shared -fPIC -o \"" + shared_lib + "\" \"" + filename + "\" RobotBase.o -I. -std=c++20";

            std::cout << "Compiling " << filename << std::endl;

            if (std::system(compile_cmd.c_str()) != 0) {
                std::cerr << "Compilation failed." << std::endl;
                continue;
            }

            void* handle = nullptr;

            RobotBase* robot = loadRobot("./" + shared_lib, handle);

            if (robot != nullptr) {
                robot->m_name = name.substr(6);
                robot->set_boundaries(m_rows, m_cols);

                m_robots.push_back(robot);
                m_handles.push_back(handle);

                std::cout << "Loaded " << robot->m_name << std::endl;
            }
        }
    }
}

Arena::~Arena() {
    for (RobotBase* robot : m_robots) {
        delete robot;
    }

    for (void* handle : m_handles) {
        dlclose(handle);
    }
}

bool Arena::isEmptyPosition(int row, int col) {
    return isValidPosition(row, col) && m_board[row][col] == '.';
}

void Arena::placeRobots() {
    char character = 'a';

    for (RobotBase* robot : m_robots) {
        if (character > 'z') {
            std::cerr << "Too many robots." << std::endl;
            return;
        }

        int row;
        int col;
        int attempts = 0;

        do {
            row = std::rand() % m_rows;
            col = std::rand() % m_cols;
            attempts++;

            if (attempts > m_rows * m_cols * 10) {
                std::cerr << "Unable to place robot." << std::endl;
                return;
            }
        } 

        while (!isEmptyPosition(row, col));

        robot->move_to(row, col);
        robot->m_character = character;

        m_board[row][col] = character;
        character++;
    }
}

void Arena::placeObstacles() {
    int numObstacles = 5 + std::rand() % 11;

    char obstacles[] = {'F', 'P', 'M'};

    for (int i = 0; i < numObstacles; i++) {
        int row;
        int col;
        int attempts = 0;

        do {
            row = std::rand() % m_rows;
            col = std::rand() % m_cols;
            attempts++;

            if (attempts > m_rows * m_cols * 10) {
                return;
            }
        }

        while (!isEmptyPosition(row, col));

        int type = std::rand() % 3;

        m_board[row][col] = obstacles[type];
    }
}