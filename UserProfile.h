#ifndef USERPROFILE_H
#define USERPROFILE_H

#include <string>
#include <vector>
#include <iostream>
using namespace std;

struct UserProfile{
    string name;
    int age;
    string bio;
    vector<string> interests;

    UserProfile():age(0){}
    
    UserProfile(string n,int a,string b,vector<string> i)
        :name(n),age(a),bio(b),interests(i){}

    void display() const{
        cout<<"Name: " << name<<endl;
        cout<<"Age : "<<age <<endl;
        cout<<"Bio : "<<bio<<endl;
        for(auto& x:interests) cout<<x<<" ";
        cout<<endl;
    }
};

#endif