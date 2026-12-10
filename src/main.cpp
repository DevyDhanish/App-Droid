#include <iostream>

#include "ConfigReader.hpp"


int main(){
    ConfigReader *jsonConfigReader = new JsonConfigReader();


    Config config = jsonConfigReader->ReadConfig("config.json");


    std::cout << config.GetAdbPath();
    std::cout << config.GetGrpcPort();

    
    return 0;
}