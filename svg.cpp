#include "svg.h"

namespace svg {

using namespace std::literals;

void Object::Render(const RenderContext& context) const {
    context.RenderIndent();
    RenderObject(context);
    context.out << std::endl;
}

Circle& Circle::SetCenter(Point center) {
    center_ = center;
    return *this;
}

Circle& Circle::SetRadius(double radius) {
    radius_ = radius;
    return *this;
}

void Circle::RenderObject(const RenderContext& context) const {
    auto& out = context.out;
    out << "<circle";
    
    out << " cx=\"" << center_.x << "\""
        << " cy=\"" << center_.y << "\""
        << " r=\"" << radius_ << "\"";

    RenderAttrs(out);
    
    out << "/>";
}

Polyline& Polyline::AddPoint(Point point) {
    points_.push_back(point);
    return *this;
}

void Polyline::RenderObject(const RenderContext& context) const {
    auto& out = context.out;
    out << "<polyline";

    out << " points=\"";
    bool first = true;
    for (const auto& point : points_) {
        if (first) {
            first = false;
        } else {
            out << " ";
        }
        out << point.x << "," << point.y;
    }
    out << "\"";

    RenderAttrs(out);
    
    out << "/>";
}

Text& Text::SetPosition(Point pos) {
    position_ = pos;
    return *this;
}

Text& Text::SetOffset(Point offset) {
    offset_ = offset;
    return *this;
}

Text& Text::SetFontSize(uint32_t size) {
    font_size_ = size;
    return *this;
}

Text& Text::SetFontFamily(std::string font_family) {
    font_family_ = std::move(font_family);
    return *this;
}

Text& Text::SetFontWeight(std::string font_weight) {
    font_weight_ = std::move(font_weight);
    return *this;
}

Text& Text::SetData(std::string data) {
    data_ = std::move(data);
    return *this;
}

void Text::RenderObject(const RenderContext& context) const {
    auto& out = context.out;
    out << "<text";
    RenderAttrs(out);

    out << " x=\"" << position_.x << "\""
        << " y=\"" << position_.y << "\"";

    out << " dx=\"" << offset_.x << "\""
        << " dy=\"" << offset_.y << "\"";

    out << " font-size=\"" << font_size_ << "\"";
    if (!font_family_.empty()) {
        out << " font-family=\"" << font_family_ << "\"";
    }
    if (!font_weight_.empty()) {
        out << " font-weight=\"" << font_weight_ << "\"";
    }
    
    out << ">";
    out << data_;
    out << "</text>";
}

void Document::AddPtr(std::unique_ptr<Object>&& obj) {
    objects_.push_back(std::move(obj));
}

void Document::Render(std::ostream& out) const {
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n";
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\">\n";
    
    RenderContext context(out, 2, 2);
    for (const auto& obj : objects_) {
        obj->Render(context);
    }
    
    out << "</svg>";
}

void Document::Draw(ObjectContainer& container) const {
    (void)container;
}

void DrawPicture(const std::vector<std::unique_ptr<Drawable>>& picture, ObjectContainer& target) {
    for (const auto& drawable : picture) {
        if (drawable) {
            drawable->Draw(target);
        }
    }
}

}