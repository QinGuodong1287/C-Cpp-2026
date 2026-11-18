#include <iostream>
#include <vector>

using namespace std;

class Animal
{
public:
    virtual void shout() = 0;
};

class Dog: public Animal
{
public:
    void shout()
    {
        cout << "Woof! Woof!" << endl;
    }
};

class Cat: public Animal
{
public:
    void shout()
    {
        cout << "Meow! Meow!" << endl;
    }
};

class Bird: public Animal
{
public:
    void shout()
    {
        cout << "Tweet! Tweet!" << endl;
    }
};

class WolfDog: public Dog
{
public:
    void shout()
    {
        cout << "Ahooo! Ahooo!" << endl;
    }
};

class Zoo
{
public:
    Zoo()
    {
        ;
    }

    ~Zoo()
    {
        size_t total = animals.size();
        for(size_t i = 0; i < total; i ++)
        {
            delete this->animals[i];
        }
        this->animals.erase(this->animals.begin(), this->animals.end());
    }

    void add_animal(Animal *animal)
    {
        this->animals.push_back(animal);
    }

    void shout()
    {
        size_t total = animals.size();
        for(size_t i = 0; i < total; i ++)
        {
            this->animals[i]->shout();
        }
    }

protected:
    vector<Animal *> animals;
};

int main()
{
    Zoo zoo = Zoo();
    zoo.add_animal(new Dog());
    zoo.add_animal(new Cat());
    zoo.add_animal(new Bird());
    zoo.add_animal(new WolfDog());
    cout << "Hello, World!" << endl;
    zoo.shout();
    return 0;
}
