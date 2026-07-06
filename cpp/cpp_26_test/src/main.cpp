
#include <iostream>
#include <filesystem>
#include <cassert>

#include "util/io/binary.h"


struct person {
    std::string name;
    int         age;
    bool        is_student;

    SERIALIZE(&person::name, &person::age, &person::is_student);
};


int main() {

    person p{"Alice", 30, false};

    auto ec = GLT::serializer::binary("test.dat", p, GLT::serializer::option::save);
    assert(!ec);

    p.name = "ERROR";
    p.age = 0;
    p.is_student = true;
    
    ec = GLT::serializer::binary("test.dat", p, GLT::serializer::option::load);
    assert(!ec);
    assert(p.name == "Alice");
}
