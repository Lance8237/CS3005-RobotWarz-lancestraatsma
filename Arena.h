#pragma once
#include <iostream>
#include <vector>
#include "RobotBase.h"

class Arena {
    private:
        int m_rows; //arena rows
        int m_cols; //arena columns
        int m_round; //round number
        std::vector<std::vector<char>> m_board; //2 dimensional grid

        void displayBoard(); //display the board
        bool isValidPosition(int row, int col); //checks if robot is within arena

        std::vector<RobotBase*> m_robots; //pointers of every loaded robot
        std::vector<void*> m_handles; //handles to the shared libs
        void loadRobots(); //discovers and compiles all robots
        RobotBase* loadRobot(const std::string& shared_lib, void*& handle); //loads one individual shared lib

        void placeRobots(); //randomly place the robots
        void placeObstacles(); //randomly place obstacles
        bool isEmptyPosition(int row, int col); //check if cell is available


    public:
        Arena(int rows, int cols); //constructor
        void runGame(); //start game
        ~Arena(); //destructor
};