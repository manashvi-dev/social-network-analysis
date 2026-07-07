#ifndef USERPROFILE_H
#define USERPROFILE_H

#include <string>
#include <vector>
#include <iostream>

struct UserProfile{
    std::string name;
    int age;
    std::string bio;
    std::vector<std::string> interests;

    UserProfile():age(0){}
    
    UserProfile(std::string n,int a,std::string b,std::vector<std::string> i)
        :name(n),age(a),bio(b),interests(i){}

    void display() const{
        std::cout<<"Name: " << name<<std::endl;
        std::cout<<"Age : "<<age <<std::endl;
        std::cout<<"Bio : "<<bio<<std::endl;
        for(auto& x:interests) std::cout<<x<<" ";
        std::cout<<std::endl;
    }
};

#endif
