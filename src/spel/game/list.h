// A list with virtual functions, which the configuration files and the console use. The names are
// ours.
#ifndef GAME_LIST_H
#define GAME_LIST_H

#include <list>
#include <vector>

template <class T> class IList
{
public:
    virtual int GetCount() = 0;
    virtual void Clear() = 0;
    virtual T& GetLast() = 0;
    virtual T& GetFirst() = 0;
};

template <class T> class List : public IList<T>
{
public:
    virtual int GetCount()
    {
        return m_items.size();
    }

    virtual void Clear()
    {
        m_items.clear();
    }

    virtual T& GetLast()
    {
        return m_items.back();
    }

    virtual T& GetFirst()
    {
        return m_items.front();
    }

    // Gives the index of the new item.
    int Add(const T& item)
    {
        m_items.push_back(item);
        return m_items.size() - 1;
    }

    void AddFirst(const T& item)
    {
        m_items.push_front(item);
    }

    void Remove(int index)
    {
        m_items.erase(GetPosition(index));
    }

    T& operator[](int index)
    {
        return *GetPosition(index);
    }

    T& Get(int index)
    {
        std::list<T>::iterator position = GetPosition(index);
        return *position;
    }

private:
    std::list<T>::iterator GetPosition(int index)
    {
        std::list<T>::iterator position = m_items.begin();
        for (int i = 0; i < index; i++)
            position++;
        return position;
    }

    std::list<T> m_items;
};

// A list that makes its vector itself. CHudList in hud_object.h is the same one for the HUD.
template <class T> class VectorList
{
public:
    VectorList()
    {
        m_items = new std::vector<T>;
    }

    ~VectorList()
    {
        if (m_items)
            delete m_items;
        m_items = 0;
    }

    virtual int GetCount()
    {
        return m_items->size();
    }

    virtual void Clear()
    {
        m_items->clear();
    }

    virtual T& GetLast()
    {
        return (*m_items)[GetCount() - 1];
    }

    virtual T& GetFirst()
    {
        return (*m_items)[0];
    }

    void Add(const T& item)
    {
        m_items->push_back(item);
    }

    T& operator[](int index)
    {
        return (*m_items)[index];
    }

private:
    std::vector<T>* m_items;
};

#endif
