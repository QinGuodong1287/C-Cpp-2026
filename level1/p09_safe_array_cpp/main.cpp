#include <iostream>
#include <cstring>

using namespace std;

class ElementProxy
{
public:
    ElementProxy(int *value): value(value) {}
    
    void operator=(int new_value)
    {
        *value = new_value;
    }

    operator int()
    {
        return *value;
    }

protected:
    int *value;
};

template <typename T>
class SafeArray
{
public:
    SafeArray(size_t size)
    {
        this->size = size;
        this->array = new T[size];
        memset(this->array, 0, size * sizeof(T));
    }

    ~SafeArray()
    {
        delete []this->array;
        this->array = nullptr;
        this->size = 0;
    }
    /*
    ElementProxy operator[](size_t index)
    {
        return ElementProxy(this->array + index);
    }
    */
    T &operator[](size_t index)
    {
        if(index >= this->size)
        {
            throw "Index is out of range.";
        }
        return this->array[index];
    }

    T at(size_t index)
    {
        if(index >= this->size)
        {
            throw "Index is out of range.";
        }
        return this->array[index];
    }

    void set(size_t index, T value)
    {
        if(index >= this->size)
        {
            throw "Index is out of range.";
        }
        this->array[index] = value;
    }

protected:
    size_t size;
    T *array;
};

int main()
{
    cout << "Hello, World!" << endl;
    SafeArray<int> arr(10);
    try
    {
        // arr.set(0, 0);
        arr[0] = 1;
        // cout << "arr[0] = " << arr.at(0) << endl;
        cout << "arr[0] = " << arr[0] << endl;
        // cout << "arr[10] = " << arr.at(10) << endl;
        cout << "arr[10] = " << arr[10] << endl;
    }
    catch(const char *exception_reason)
    {
        cerr << exception_reason << endl;
    }
    return 0;
}
