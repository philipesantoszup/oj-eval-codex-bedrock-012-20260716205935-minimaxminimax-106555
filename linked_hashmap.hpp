/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

/**
 * In linked_hashmap, iteration ordering is differ from map,
 * which is the order in which keys were inserted into the map.
 * You should maintain a doubly-linked list running through all
 * of its entries to keep the correct iteration order.
 *
 * Note that insertion order is not affected if a key is re-inserted
 * into the map.
 */

template<
	class Key,
	class T,
	class Hash = std::hash<Key>, 
	class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
	/**
	 * the internal type of data.
	 * it should have a default constructor, a copy constructor.
	 * You can use sjtu::linked_hashmap as value_type by typedef.
	 */
	typedef pair<const Key, T> value_type;

private:
	// Node for the doubly linked list
	struct Node {
		value_type* data;
		Node* prev;
		Node* next;
		
		Node() : data(nullptr), prev(nullptr), next(nullptr) {}
		Node(const value_type& val) : data(new value_type(val)), prev(nullptr), next(nullptr) {}
		~Node() {
			delete data;
		}
	};
	
	// Hash table bucket chain node
	struct HashNode {
		Node* node;
		HashNode* next;
		
		HashNode(Node* n) : node(n), next(nullptr) {}
	};
	
	// Hash table array
	HashNode** hashTable;
	size_t bucketSize;
	
	// Doubly linked list (for iteration order) - using dummy head/tail
	Node* head;
	Node* tail;
	size_t elementCount;
	
	// Hash and equality functions
	Hash hasher;
	Equal equaler;
	
	// Load factor threshold for rehashing
	static constexpr double LOAD_FACTOR_THRESHOLD = 0.75;
	
	void rehash(size_t newSize) {
		// Create new hash table
		HashNode** newTable = new HashNode*[newSize]();
		
		// Rehash all elements by traversing DLL
		Node* cur = head->next;
		while (cur != tail) {
			size_t idx = hasher(cur->data->first) % newSize;
			
			// Add to new bucket at the beginning
			HashNode* newHashNode = new HashNode(cur);
			newHashNode->next = newTable[idx];
			newTable[idx] = newHashNode;
			
			cur = cur->next;
		}
		
		// Delete old hash table (only HashNode, not the Nodes)
		for (size_t i = 0; i < bucketSize; ++i) {
			HashNode* hn = hashTable[i];
			while (hn) {
				HashNode* tmp = hn;
				hn = hn->next;
				delete tmp;
			}
		}
		delete[] hashTable;
		
		hashTable = newTable;
		bucketSize = newSize;
	}
	
	void init() {
		bucketSize = 16;
		hashTable = new HashNode*[bucketSize]();
		head = new Node();  // Dummy head
		tail = new Node();  // Dummy tail
		head->next = tail;
		tail->prev = head;
		elementCount = 0;
	}
	
	void copyFrom(const linked_hashmap& other) {
		init();
		
		// Copy all elements in insertion order
		Node* cur = other.head->next;
		while (cur != other.tail) {
			insert(*(cur->data));
			cur = cur->next;
		}
	}
	
	void clearAll() {
		// Clear the linked list - this deletes all Node objects
		Node* cur = head->next;
		while (cur != tail) {
			Node* nxt = cur->next;
			delete cur;
			cur = nxt;
		}
		head->next = tail;
		tail->prev = head;
		
		// Clear the hash table - only delete HashNode objects, NOT the nodes
		for (size_t i = 0; i < bucketSize; ++i) {
			HashNode* hn = hashTable[i];
			while (hn) {
				HashNode* tmp = hn;
				hn = hn->next;
				delete tmp;
			}
			hashTable[i] = nullptr;
		}
		
		elementCount = 0;
	}
	
	// Internal helper to find a node
	Node* findNodeInternal(const Key& key) const {
		size_t idx = hasher(key) % bucketSize;
		HashNode* hn = hashTable[idx];
		while (hn) {
			if (equaler(hn->node->data->first, key)) {
				return hn->node;
			}
			hn = hn->next;
		}
		return nullptr;
	}

public:
	/**
	 * see BidirectionalIterator at CppReference for help.
	 *
	 * if there is anything wrong throw invalid_iterator.
	 *     like it = linked_hashmap.begin(); --it;
	 *       or it = linked_hashmap.end(); ++end();
	 */
	class const_iterator;
	class iterator {
	public:
		// Make members public for easier access
		Node* node;
		const linked_hashmap* map;
		
		friend class linked_hashmap;
		friend class const_iterator;
		
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::output_iterator_tag;


		iterator() : node(nullptr), map(nullptr) {
		}
		
		iterator(Node* n, const linked_hashmap* m) : node(n), map(m) {
		}
		
		iterator(const iterator &other) : node(other.node), map(other.map) {
		}
		
		iterator operator++(int) {
			iterator tmp = *this;
			if (node) node = node->next;
			return tmp;
		}
		
		iterator & operator++() {
			if (node) node = node->next;
			return *this;
		}
		
		iterator operator--(int) {
			iterator tmp = *this;
			if (node) node = node->prev;
			return tmp;
		}
		
		iterator & operator--() {
			if (node) node = node->prev;
			return *this;
		}
		
		value_type & operator*() const {
			return *(node->data);
		}
		
		bool operator==(const iterator &rhs) const {
			return node == rhs.node && map == rhs.map;
		}
		
		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node && map == rhs.map;
		}
		
		bool operator!=(const iterator &rhs) const {
			return !(*this == rhs);
		}
		
		bool operator!=(const const_iterator &rhs) const {
			return !(*this == rhs);
		}

		value_type* operator->() const noexcept {
			return node->data;
		}
	};
 
	class const_iterator {
	public:
		Node* node;
		const linked_hashmap* map;
		
		friend class linked_hashmap;
		
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = const value_type*;
		using reference = const value_type&;
		using iterator_category = std::output_iterator_tag;
		
		const_iterator() : node(nullptr), map(nullptr) {
		}
		
		const_iterator(Node* n, const linked_hashmap* m) : node(n), map(m) {
		}
		
		const_iterator(const const_iterator &other) : node(other.node), map(other.map) {
		}
		
		const_iterator(const iterator &other) : node(other.node), map(other.map) {
		}
		
		const_iterator operator++(int) {
			const_iterator tmp = *this;
			if (node) node = node->next;
			return tmp;
		}
		
		const_iterator & operator++() {
			if (node) node = node->next;
			return *this;
		}
		
		const_iterator operator--(int) {
			const_iterator tmp = *this;
			if (node) node = node->prev;
			return tmp;
		}
		
		const_iterator & operator--() {
			if (node) node = node->prev;
			return *this;
		}
		
		const value_type & operator*() const {
			return *(node->data);
		}
		
		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node && map == rhs.map;
		}
		
		bool operator==(const iterator &rhs) const {
			return node == rhs.node && map == rhs.map;
		}
		
		bool operator!=(const const_iterator &rhs) const {
			return !(*this == rhs);
		}
		
		bool operator!=(const iterator &rhs) const {
			return !(*this == rhs);
		}
		
		const value_type* operator->() const noexcept {
			return node->data;
		}
	};
 
	linked_hashmap() {
		init();
	}
	
	linked_hashmap(const linked_hashmap &other) {
		copyFrom(other);
	}
 
	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this != &other) {
			clearAll();
			delete[] hashTable;
			delete head;
			delete tail;
			copyFrom(other);
		}
		return *this;
	}
 
	~linked_hashmap() {
		clearAll();
		delete[] hashTable;
		delete head;
		delete tail;
	}
 
	T & at(const Key &key) {
		Node* node = findNodeInternal(key);
		if (!node) throw index_out_of_bound();
		return node->data->second;
	}
	
	const T & at(const Key &key) const {
		Node* node = findNodeInternal(key);
		if (!node) throw index_out_of_bound();
		return node->data->second;
	}
 
	T & operator[](const Key &key) {
		Node* node = findNodeInternal(key);
		if (node) {
			return node->data->second;
		}
		
		// Key doesn't exist, insert a new element
		pair<const Key, T> value(key, T());
		return insert(value).first->second;
	}
 
	const T & operator[](const Key &key) const {
		return at(key);
	}
 
	iterator begin() {
		return iterator(head->next, this);
	}
	const_iterator cbegin() const {
		return const_iterator(head->next, this);
	}
 
	iterator end() {
		return iterator(tail, this);
	}
	const_iterator cend() const {
		return const_iterator(tail, this);
	}
 
	bool empty() const {
		return elementCount == 0;
	}
 
	size_t size() const {
		return elementCount;
	}
 
	void clear() {
		clearAll();
	}
 
	pair<iterator, bool> insert(const value_type &value) {
		Node* existing = findNodeInternal(value.first);
		if (existing) {
			return pair<iterator, bool>(iterator(existing, this), false);
		}
		
		if (elementCount + 1 > bucketSize * LOAD_FACTOR_THRESHOLD) {
			rehash(bucketSize * 2);
		}
		
		size_t idx = hasher(value.first) % bucketSize;
		
		Node* newNode = new Node(value);
		
		// Insert at the end of the linked list (before tail)
		newNode->prev = tail->prev;
		newNode->next = tail;
		tail->prev->next = newNode;
		tail->prev = newNode;
		
		// Add to hash table
		HashNode* hashNode = new HashNode(newNode);
		hashNode->next = hashTable[idx];
		hashTable[idx] = hashNode;
		
		elementCount++;
		return pair<iterator, bool>(iterator(newNode, this), true);
	}
 
	void erase(iterator pos) {
		// Validate iterator
		if (pos == end() || pos.node == nullptr || pos.node == tail) {
			throw invalid_iterator();
		}
		if (pos.map != this) {
			throw invalid_iterator();
		}
		
		Node* node = pos.node;
		
		// Remove from linked list
		node->prev->next = node->next;
		node->next->prev = node->prev;
		
		// Remove from hash table
		size_t idx = hasher(node->data->first) % bucketSize;
		HashNode* prevHn = nullptr;
		HashNode* hn = hashTable[idx];
		while (hn) {
			if (hn->node == node) {
				if (prevHn) {
					prevHn->next = hn->next;
				} else {
					hashTable[idx] = hn->next;
				}
				delete hn;
				break;
			}
			prevHn = hn;
			hn = hn->next;
		}
		
		elementCount--;
		delete node;
	}
 
	size_t count(const Key &key) const {
		return findNodeInternal(key) ? 1 : 0;
	}
 
	iterator find(const Key &key) {
		Node* node = findNodeInternal(key);
		if (node) {
			return iterator(node, this);
		}
		return end();
	}
	
	const_iterator find(const Key &key) const {
		Node* node = findNodeInternal(key);
		if (node) {
			return const_iterator(node, this);
		}
		return cend();
	}
};

}

#endif
