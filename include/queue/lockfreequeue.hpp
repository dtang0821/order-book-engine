template<typename T>
class LockFreeQueue{
    public:
        bool push(T item);
        bool pop(T& item);
};