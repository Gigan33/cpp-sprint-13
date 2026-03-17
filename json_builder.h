#pragma once

#include "json.h"
#include <stdexcept>

namespace json {

class Builder;
class DictContext;
class ArrayContext;
class KeyContext;

class BaseContext {
public:
    BaseContext(Builder& builder) : builder_(builder) {}
    
    DictContext StartDict();
    ArrayContext StartArray();
    Builder& EndDict();
    Builder& EndArray();
    
protected:
    Builder& builder_;
};

class Builder : public BaseContext {
public:
    Builder();
    
    KeyContext Key(std::string key);
    Builder& Value(Node value);
    
    Builder& Value(std::nullptr_t);
    Builder& Value(int value);
    Builder& Value(double value);
    Builder& Value(bool value);
    Builder& Value(std::string value);
    Builder& Value(const char* value);
    Builder& Value(Array value);
    Builder& Value(Dict value);
    
    Node Build();


private:
    friend class BaseContext;
    friend class DictContext; 
    friend class ArrayContext;
    friend class KeyContext;
    
    Node root_{nullptr};
    std::vector<Node*> nodes_stack_;
    
    void AddNode(Node node, bool push_to_stack = false);
    void StartContainer(Node container);
};

class DictContext {
public:
    DictContext(Builder& builder) : builder_(builder) {}

    KeyContext Key(std::string key);
    Builder& EndDict();
    
    Node Build() = delete;
    DictContext StartDict() = delete;
    ArrayContext StartArray() = delete;
    Builder& EndArray() = delete;
    Builder& Value(Node) = delete;

    Builder& Value(std::nullptr_t) = delete;
    Builder& Value(int) = delete;
    Builder& Value(double) = delete;
    Builder& Value(bool) = delete;
    Builder& Value(const std::string&) = delete;
    Builder& Value(std::string&&) = delete;
    Builder& Value(const char*) = delete;
    Builder& Value(Array) = delete;
    Builder& Value(Dict) = delete;

private:
    Builder& builder_;
};

class ArrayContext : public BaseContext {
public:
    ArrayContext(Builder& builder) : BaseContext(builder) {}
    
    ArrayContext Value(Node value);
    DictContext StartDict();
    ArrayContext StartArray();
    Builder& EndArray();
    
    ArrayContext Value(std::nullptr_t);
    ArrayContext Value(int value);
    ArrayContext Value(double value);
    ArrayContext Value(bool value);
    ArrayContext Value(const std::string& value);
    ArrayContext Value(std::string&& value);
    ArrayContext Value(const char* value);
    ArrayContext Value(Array value);
    ArrayContext Value(Dict value);
    
    KeyContext Key(std::string key) = delete;
    Builder& EndDict() = delete;
};

class KeyContext : public BaseContext {
public:
    KeyContext(Builder& builder) : BaseContext(builder) {}
    
    DictContext Value(Node value);
    DictContext StartDict();
    ArrayContext StartArray();
    
    DictContext Value(std::nullptr_t);
    DictContext Value(int value);
    DictContext Value(double value);
    DictContext Value(bool value);
    DictContext Value(const std::string& value);
    DictContext Value(std::string&& value);
    DictContext Value(const char* value);
    DictContext Value(Array value);
    DictContext Value(Dict value);
    
    KeyContext Key(std::string key) = delete;
    Builder& EndDict() = delete;
    Builder& EndArray() = delete;
};

} 