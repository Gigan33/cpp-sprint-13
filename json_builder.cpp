#include "json_builder.h"

using namespace std;

namespace json {

DictContext BaseContext::StartDict() {
    builder_.StartContainer(Dict{});
    return DictContext(builder_);
}

void Builder::StartContainer(Node container) {
    if (nodes_stack_.empty()) {
        if (!root_.IsNull()) {
            throw logic_error("Multiple root values");
        }
        root_ = std::move(container);
        nodes_stack_.push_back(&root_);
    } else {
        Node* context = nodes_stack_.back();
        if (context->IsArray()) {
            Array& array = std::get<Array>(context->GetValue());
            array.push_back(std::move(container));
            nodes_stack_.push_back(&array.back());
        } else if (context->IsNull()) {
            *context = std::move(container);
            nodes_stack_.push_back(context);
        } else {
            throw logic_error("StartContainer called in invalid context");
        }
    }
}

ArrayContext BaseContext::StartArray() {
    builder_.StartContainer(Array{});
    return ArrayContext(builder_);
}

Builder& BaseContext::EndDict() {
    if (builder_.nodes_stack_.empty() || !builder_.nodes_stack_.back()->IsMap()) {
        throw logic_error("EndDict called without active dictionary");
    }
    builder_.nodes_stack_.pop_back();
    return builder_;
}

Builder& BaseContext::EndArray() {
    if (builder_.nodes_stack_.empty() || !builder_.nodes_stack_.back()->IsArray()) {
        throw logic_error("EndArray called without active array");
    }
    builder_.nodes_stack_.pop_back();
    return builder_;
}

Builder::Builder() : BaseContext(*this) {}

KeyContext Builder::Key(string key) {
    if (nodes_stack_.empty()) {
        throw logic_error("Key called outside of dictionary");
    }
    
    Node* context = nodes_stack_.back();
    if (!context->IsMap()) {
        throw logic_error("Key called outside of dictionary");
    }

    Dict& dict = std::get<Dict>(context->GetValue());
    auto [it, inserted] = dict.emplace(std::move(key), nullptr);
    if (!inserted) {
        throw logic_error("Duplicate key in dictionary");
    }

    AddNode(Node(nullptr), true);
    return KeyContext(*this);
}

Builder& Builder::Value(Node value) {
    AddNode(std::move(value), false);
    return *this;
}

Builder& Builder::Value(std::nullptr_t) {
    AddNode(Node(nullptr));
    return *this;
}

Builder& Builder::Value(int value) {
    AddNode(Node(value));
    return *this;
}

Builder& Builder::Value(double value) {
    AddNode(Node(value));
    return *this;
}

Builder& Builder::Value(bool value) {
    AddNode(Node(value));
    return *this;
}

Builder& Builder::Value(std::string value) {
    AddNode(Node(std::move(value)), false); // по значению
    return *this;
}

Builder& Builder::Value(const char* value) {
    AddNode(Node(string(value)));
    return *this;
}

Builder& Builder::Value(Array value) {
    AddNode(Node(move(value)));
    return *this;
}

Builder& Builder::Value(Dict value) {
    AddNode(Node(move(value)));
    return *this;
}

Node Builder::Build() {
    if (!nodes_stack_.empty()) {
        throw logic_error("Build called with unfinished structure");
    }
    if (root_.IsNull()) {
        throw logic_error("Build called without any value");
    }
    return move(root_);
}

void Builder::AddNode(Node node, bool push_to_stack) {
    if (nodes_stack_.empty()) {
        if (!root_.IsNull()) {
            throw logic_error("Multiple root values");
        }
        root_ = std::move(node);
        return;
    }
    
    Node* context = nodes_stack_.back();
    if (context->IsArray()) {
        Array& array = std::get<Array>(context->GetValue());
        array.push_back(std::move(node));
        if (push_to_stack) {
            nodes_stack_.push_back(&array.back());
        }
    } else if (context->IsNull()) {
        *context = std::move(node);
        if (!push_to_stack) {
            nodes_stack_.pop_back();
        }
    } else {
        throw logic_error("Adding value in invalid context");
    }
}


KeyContext DictContext::Key(std::string key) {
    return builder_.Key(move(key));
}

Builder& DictContext::EndDict() {
    return builder_.EndDict();
}

ArrayContext ArrayContext::Value(Node value) {
    builder_.Value(move(value));
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(std::nullptr_t) {
    builder_.Value(nullptr);
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(int value) {
    builder_.Value(value);
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(double value) {
    builder_.Value(value);
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(bool value) {
    builder_.Value(value);
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(const std::string& value) {
    builder_.Value(value);
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(std::string&& value) {
    builder_.Value(move(value));
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(const char* value) {
    builder_.Value(value);
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(Array value) {
    builder_.Value(move(value));
    return ArrayContext(builder_);
}

ArrayContext ArrayContext::Value(Dict value) {
    builder_.Value(move(value));
    return ArrayContext(builder_);
}

DictContext ArrayContext::StartDict() {
    return builder_.StartDict();
}

ArrayContext ArrayContext::StartArray() {
    return builder_.StartArray();
}

Builder& ArrayContext::EndArray() {
    return builder_.EndArray();
}

DictContext KeyContext::Value(Node value) {
    builder_.Value(move(value));
    return DictContext(builder_);
}

DictContext KeyContext::Value(std::nullptr_t) {
    builder_.Value(nullptr);
    return DictContext(builder_);
}

DictContext KeyContext::Value(int value) {
    builder_.Value(value);
    return DictContext(builder_);
}

DictContext KeyContext::Value(double value) {
    builder_.Value(value);
    return DictContext(builder_);
}

DictContext KeyContext::Value(bool value) {
    builder_.Value(value);
    return DictContext(builder_);
}

DictContext KeyContext::Value(const std::string& value) {
    builder_.Value(value);
    return DictContext(builder_);
}

DictContext KeyContext::Value(std::string&& value) {
    builder_.Value(move(value));
    return DictContext(builder_);
}

DictContext KeyContext::Value(const char* value) {
    builder_.Value(value);
    return DictContext(builder_);
}

DictContext KeyContext::Value(Array value) {
    builder_.Value(move(value));
    return DictContext(builder_);
}

DictContext KeyContext::Value(Dict value) {
    builder_.Value(move(value));
    return DictContext(builder_);
}

DictContext KeyContext::StartDict() {
    return builder_.StartDict();
}

ArrayContext KeyContext::StartArray() {
    return builder_.StartArray();
}

}