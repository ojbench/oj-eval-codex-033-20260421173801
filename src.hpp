#ifndef SJTU_LIST_HPP
#define SJTU_LIST_HPP

#include <cstddef>
#include <utility>
#include <new>
#include <stdexcept>

namespace sjtu {
/**
 * Doubly-linked list similar to std::list (subset).
 */
template <typename T> class list {
protected:
  struct node {
    node *prev;
    node *next;
    alignas(T) unsigned char storage[sizeof(T)];
    T *data() { return reinterpret_cast<T*>(storage); }
    const T *data() const { return reinterpret_cast<const T*>(storage); }
    node(): prev(this), next(this) {}
    template <class U>
    explicit node(const U &value): prev(this), next(this) {
      ::new (static_cast<void*>(storage)) T(value);
    }
    ~node() {}
  };

  node sentinel; // sentinel (circular) list head/tail marker
  size_t sz = 0;

  static node* insert_before(node *pos, node *cur) {
    cur->prev = pos->prev;
    cur->next = pos;
    pos->prev->next = cur;
    pos->prev = cur;
    return cur;
  }

  static node* unlink(node *pos) {
    pos->prev->next = pos->next;
    pos->next->prev = pos->prev;
    pos->prev = pos->next = pos; // isolate
    return pos;
  }

  static void destroy_node(node *p) {
    p->data()->~T();
    operator delete(p);
  }

  static node* make_node(const T &value) {
    void *mem = operator new(sizeof(node));
    node *p = new (mem) node; // construct base part
    // Manually construct T into storage
    try {
      ::new (static_cast<void*>(p->storage)) T(value);
    } catch (...) {
      p->~node();
      operator delete(p);
      throw;
    }
    return p;
  }

  void clear_nodes() noexcept {
    node *cur = sentinel.next;
    while (cur != &sentinel) {
      node *nxt = cur->next;
      cur->data()->~T();
      operator delete(cur);
      cur = nxt;
    }
    sentinel.next = sentinel.prev = &sentinel;
    sz = 0;
  }

public:
  class const_iterator;
  class iterator {
    friend class list;
    friend class const_iterator;
    list *owner = nullptr;
    node *ptr = nullptr;
  public:
    iterator() = default;
    iterator(list *o, node *p): owner(o), ptr(p) {}

    iterator &operator++() { // pre
      ptr = ptr->next;
      return *this;
    }
    iterator operator++(int) { // post
      iterator tmp = *this;
      ++(*this);
      return tmp;
    }
    iterator &operator--() {
      ptr = ptr->prev;
      return *this;
    }
    iterator operator--(int) {
      iterator tmp = *this;
      --(*this);
      return tmp;
    }
    T &operator*() const noexcept { return *(ptr->data()); }
    T *operator->() const noexcept { return ptr->data(); }
    friend bool operator==(const iterator &a, const iterator &b) {
      return a.ptr == b.ptr;
    }
    friend bool operator!=(const iterator &a, const iterator &b) {
      return !(a == b);
    }
  };

  class const_iterator {
    friend class list;
    const list *owner = nullptr;
    const node *ptr = nullptr;
  public:
    const_iterator() = default;
    const_iterator(const list *o, const node *p): owner(o), ptr(p) {}
    const_iterator(const iterator &it): owner(it.owner), ptr(it.ptr) {}

    const_iterator &operator++() { ptr = ptr->next; return *this; }
    const_iterator operator++(int) { auto tmp = *this; ++(*this); return tmp; }
    const_iterator &operator--() { ptr = ptr->prev; return *this; }
    const_iterator operator--(int) { auto tmp = *this; --(*this); return tmp; }
    const T &operator*() const noexcept { return *(ptr->data()); }
    const T *operator->() const noexcept { return ptr->data(); }
    friend bool operator==(const const_iterator &a, const const_iterator &b) {
      return a.ptr == b.ptr;
    }
    friend bool operator!=(const const_iterator &a, const const_iterator &b) {
      return !(a == b);
    }
    friend bool operator==(const const_iterator &a, const iterator &b) {
      return a.ptr == b.ptr;
    }
    friend bool operator!=(const const_iterator &a, const iterator &b) {
      return !(a == b);
    }
  };

  // constructors
  list() : sentinel(), sz(0) { sentinel.next = sentinel.prev = &sentinel; }

  list(const list &other) : list() {
    for (auto it = other.cbegin(); it != other.cend(); ++it) push_back(*it);
  }

  list &operator=(const list &other) {
    if (this == &other) return *this;
    clear();
    for (auto it = other.cbegin(); it != other.cend(); ++it) push_back(*it);
    return *this;
  }

  ~list() { clear_nodes(); }

  T &front() noexcept { return *(sentinel.next->data()); }
  T &back() noexcept { return *(sentinel.prev->data()); }
  const T &front() const noexcept { return *(sentinel.next->data()); }
  const T &back() const noexcept { return *(sentinel.prev->data()); }

  iterator begin() noexcept { return iterator(this, sentinel.next); }
  const_iterator cbegin() const noexcept { return const_iterator(this, sentinel.next); }
  iterator end() noexcept { return iterator(this, const_cast<node*>(&sentinel)); }
  const_iterator cend() const noexcept { return const_iterator(this, &sentinel); }

  bool empty() const noexcept { return sz == 0; }
  size_t size() const noexcept { return sz; }

  void clear() noexcept { clear_nodes(); }

  iterator insert(iterator pos, const T &value) {
    if (pos.owner != this) throw std::invalid_argument("iterator not belong to this list");
    node *n = static_cast<node*>(operator new(sizeof(node)));
    // construct base
    new (n) node;
    try { ::new (static_cast<void*>(n->storage)) T(value); }
    catch (...) { n->~node(); operator delete(n); throw; }
    insert_before(pos.ptr, n);
    ++sz;
    return iterator(this, n);
  }

  iterator erase(iterator pos) noexcept {
    node *p = pos.ptr;
    node *nxt = p->next;
    unlink(p);
    p->data()->~T();
    operator delete(p);
    --sz;
    return iterator(this, nxt);
  }

  void push_front(const T &value) { insert(begin(), value); }
  void push_back(const T &value) { insert(end(), value); }

  void pop_front() noexcept { erase(begin()); }
  void pop_back() noexcept { auto it = end(); --it; erase(it); }
};

} // namespace sjtu

#endif // SJTU_LIST_HPP

