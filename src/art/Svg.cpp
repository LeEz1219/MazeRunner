#include "art/SvgGeometry.hpp"
#include <expat.h>
#include <map>
#include <memory>
#include <sstream>

namespace monster_art {
namespace {
using namespace svg;
using Paths=std::vector<std::vector<std::pair<double,double>>>;
struct Node {
    std::string name;
    std::map<std::string,std::string> attributes;
    std::vector<Node> children;
    std::string get(const std::string& key, std::string fallback={}) const {
        auto it=attributes.find(key);
        return it==attributes.end()? fallback : it->second;
    }
    double number(const std::string& key, double fallback=0) const {
        if (!attributes.count(key)) return fallback;
        double v;
        if (!number_attribute(get(key),v)) throw std::runtime_error("Invalid SVG "+key);
        return v;
    }
};

// Build a small tree so <defs> after the artwork can define an earlier clip.
// Never throw through the XML callbacks or resolve document entities.
struct Document {
    Node root;
    std::vector<Node*> stack{&root};
    XML_Parser parser=nullptr;
    int nodes=0;
    static void XMLCALL start(void* data,const char* name,const char** attrs) noexcept {
        auto& d=*static_cast<Document*>(data);
        try {
            if (++d.nodes>4096 || d.stack.size()>32) {
                XML_StopParser(d.parser,XML_FALSE); return;
            }
            auto& n=d.stack.back()->children.emplace_back();
            n.name=name;
            for (;*attrs;attrs+=2) n.attributes.emplace(attrs[0],attrs[1]);
            d.stack.push_back(&n);
        } catch (...) { XML_StopParser(d.parser,XML_FALSE); }
    }
    static void XMLCALL end(void* data,const char*) noexcept {
        auto& stack=static_cast<Document*>(data)->stack;
        if (stack.size()>1) stack.pop_back();
    }
    static void XMLCALL reject_dtd(void* data,const char*,const char*,const char*,int) noexcept {
        XML_StopParser(static_cast<Document*>(data)->parser,XML_FALSE);
    }
    explicit Document(const std::string& text) {
        std::unique_ptr<XML_ParserStruct,decltype(&XML_ParserFree)> owner(XML_ParserCreate("UTF-8"),XML_ParserFree);
        parser=owner.get();
        if (!parser) throw std::runtime_error("Cannot allocate XML parser.");
        XML_SetUserData(parser,this);
        XML_SetElementHandler(parser,start,end);
        XML_SetStartDoctypeDeclHandler(parser,reject_dtd);
        if (!XML_Parse(parser,text.data(),int(text.size()),XML_TRUE) || root.children.size()!=1 ||
            root.children[0].name!="svg") throw std::runtime_error("Malformed, oversized or unsupported SVG document.");
    }
};
struct Bounds { long x=0,y=0,right=20,bottom=20; };
struct Context {
    Matrix matrix;
    Bounds clip;
    std::string fill="black",rule="nonzero";
    char layer=0;
};
long coordinate(double v) {
    long n;
    if (!grid(v,n)) throw std::runtime_error("Align SVG corners to whole pixels.");
    return n;
}
void reject_effects(const Node& n) {
    for (auto key:{"mask","filter","class","style","transform-origin","vector-effect"})
        if (n.attributes.count(key)) throw std::runtime_error(std::string("Unsupported SVG ")+key+". Flatten or export PNG.");
    if (n.get("stroke","none")!="none" || n.number("rx") || n.number("ry"))
        throw std::runtime_error("Remove strokes and rounded corners.");
}
Matrix transformed(const Node& n,Matrix parent) {
    std::string error;
    Matrix local;
    if (!parse_transform(n.get("transform"),local,error)) throw std::runtime_error(error);
    return parent.after(local);
}
Bounds rectangle(const Node& n,Matrix m) {
    double x=n.number("x"), y=n.number("y"), w=n.number("width"), h=n.number("height");
    if (w<=0 || h<=0) throw std::runtime_error("Rectangles need positive width and height.");
    double x1,y1,x2,y2;
    m.apply(x,y,x1,y1); m.apply(x+w,y+h,x2,y2);
    return {coordinate(std::min(x1,x2)),coordinate(std::min(y1,y2)),
            coordinate(std::max(x1,x2)),coordinate(std::max(y1,y2))};
}
struct Svg {
    Policy& policy;
    Drawing drawing{};
    std::map<std::string,const Node*> clips;
    std::size_t edges=0;
    explicit Svg(Policy& p):policy(p) { for(auto& row:drawing) row.fill('.'); }
    void index(const Node& n) {
        if (n.name=="clipPath") {
            auto id=n.get("id");
            if (id.empty() || !clips.emplace(id,&n).second) throw std::runtime_error("Missing or duplicate clip id.");
        }
        if (n.name=="style") throw std::runtime_error("Convert SVG styles to fill attributes.");
        for (auto& child:n.children) index(child);
    }
    Bounds intersect(const Context& ctx,const std::string& ref) {
        if (ref.size()<7 || ref.rfind("url(#",0)!=0 || ref.back()!=')') throw std::runtime_error("Expected a local clip reference.");
        auto it=clips.find(ref.substr(5,ref.size()-6));
        if (it==clips.end()) throw std::runtime_error("Missing clip "+ref);
        auto& n=*it->second;
        if (n.get("clipPathUnits","userSpaceOnUse")!="userSpaceOnUse" || n.children.size()!=1 ||
            n.children[0].name!="rect") throw std::runtime_error("Use one rectangular SVG clip or export PNG.");
        const auto& rect=n.children[0];
        for (const auto* item:{&n,&rect}) {
            reject_effects(*item);
            for (auto key:{"clip-path","visibility","display"})
                if (item->attributes.count(key)) throw std::runtime_error("Unsupported SVG clip property.");
        }
        auto a=ctx.clip,b=rectangle(rect,transformed(rect,transformed(n,ctx.matrix)));
        return {std::max(a.x,b.x),std::max(a.y,b.y),std::min(a.right,b.right),std::min(a.bottom,b.bottom)};
    }
    void paint(const Node& n,const Context& ctx) {
        bool none=false;
        std::uint32_t rgb=0;
        std::string error;
        if (!parse_paint(ctx.fill,none,rgb,error)) throw std::runtime_error(error);
        if (none) return;
        const char symbol=policy.material(rgb,n.get("id",n.name),ctx.layer);
        const auto& clip=ctx.clip;
        if (n.name=="rect") {
            auto box=rectangle(n,ctx.matrix);
            for(long y=std::max(clip.y,box.y);y<std::min(clip.bottom,box.bottom);++y)
                for(long x=std::max(clip.x,box.x);x<std::min(clip.right,box.right);++x) drawing[y][x]=symbol;
            return;
        }
        Paths paths;
        if (n.name=="path") {
            if (!parse_path(n.get("d"),paths,error)) throw std::runtime_error(error);
        } else {
            const auto points=n.get("points");
            const char* p=points.c_str();
            paths.emplace_back();
            while (*p) {
                while (*p && (std::isspace(static_cast<unsigned char>(*p)) || *p==',')) ++p;
                if (!*p) break;
                double x,y;
                if (!read_number(p,x) || !read_number(p,y)) throw std::runtime_error("Invalid polygon.");
                paths.back().emplace_back(x,y);
            }
        }
        // For each row, accumulate signed crossings at cell boundaries.
        int crossings[20][21]{};
        for (auto& path:paths) {
            if ((edges+=path.size())>32768) throw std::runtime_error("Too many SVG edges.");
            Polygon points;
            for (auto [x,y]:path) {
                double a,b;
                ctx.matrix.apply(x,y,a,b);
                points.emplace_back(coordinate(a),coordinate(b));
            }
            for (std::size_t i=0;i<points.size();++i) {
                auto [x,y]=points[i];
                auto [u,v]=points[(i+1)%points.size()];
                if (v==y) continue;
                if (x!=u) throw std::runtime_error("Use horizontal and vertical edges only.");
                for(long r=std::max(0L,std::min(y,v));r<std::min(20L,std::max(y,v));++r)
                    crossings[r][std::clamp(x,0L,20L)]+=v>y?1:-1;
            }
        }
        for(long y=clip.y;y<clip.bottom;++y) {
            int winding=0;
            for(long x=0;x<clip.right;++x) {
                winding+=crossings[y][x];
                if (x>=clip.x && (ctx.rule=="evenodd" ? winding%2!=0 : winding!=0)) drawing[y][x]=symbol;
            }
        }
    }
    void visit(const Node& n,Context ctx,bool root=false) {
        if (n.name=="defs" || n.name=="clipPath" || n.name=="title" || n.name=="desc" || n.name=="metadata") return;
        reject_effects(n);
        if (n.get("display")=="none" || n.get("visibility")=="hidden") return;
        for (auto key:{"opacity","fill-opacity"}) {
            double a=n.number(key,1);
            if (!a) return;
            if (a!=1) throw std::runtime_error("Partial opacity is unsupported.");
        }
        ctx.matrix=transformed(n,ctx.matrix);
        if (auto id=layer_symbol(n.get("id"))) ctx.layer=id;
        ctx.fill=n.get("fill",ctx.fill);
        ctx.rule=n.get("fill-rule",ctx.rule);
        if (ctx.rule!="evenodd" && ctx.rule!="nonzero") throw std::runtime_error("Unsupported fill rule.");
        if (n.get("clip-path","none")!="none") ctx.clip=intersect(ctx,n.get("clip-path"));
        if (root || n.name=="g") {
            for(auto& child:n.children) visit(child,ctx);
        } else if (n.name=="rect" || n.name=="path" || n.name=="polygon") paint(n,ctx);
        else throw std::runtime_error("Unsupported SVG element "+n.name+". Flatten or use PNG.");
    }
};
}
Drawing read_svg(const std::string& text,Policy& policy) {
    Document doc(text);
    auto& root=doc.root.children.front();
    auto box=root.get("viewBox");
    Context ctx;
    if (!box.empty()) {
        const char* p=box.c_str();
        double x,y,w,h;
        if (!read_number(p,x) || !read_number(p,y) || !read_number(p,w) || !read_number(p,h) ||
            w!=side || h!=side || std::string(p).find_first_not_of(" \t\r\n")!=std::string::npos)
            throw std::runtime_error("Use a 20x20 SVG viewBox.");
        ctx.matrix.e=-x; ctx.matrix.f=-y;
    }
    const double fallback=box.empty()?0:side;
    if (root.number("width",fallback)!=side || root.number("height",fallback)!=side)
        throw std::runtime_error("Export the outer SVG frame at 20x20.");
    Svg svg(policy);
    svg.index(root);
    svg.visit(root,ctx,true);
    return svg.drawing;
}
}
