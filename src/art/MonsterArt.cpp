#include "art/ArtLoader.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fs=std::filesystem;
namespace {
using namespace monster_art;
using Files=std::array<std::vector<fs::path>,count>;

Collection embedded() {
    Collection result{};
    for (std::size_t i=0;i<count;++i) {
        const auto& sprite=i==knight ? KNIGHT_SPRITE : i==exit_slot ? EXIT_SPRITE : MONSTER_APPEARANCES[i].sprite;
        for (int y=0;y<side;++y) std::copy_n(sprite[y].begin(),side,result[i][y].begin());
    }
    return result;
}

void validate(const Drawing& grid, std::size_t slot, Policy& policy) {
    int n=0,eyes=0,sum=0,last=-1;
    for (int y=0;y<side;++y) for (int x=0;x<side;++x) {
        char c=grid[y][x];
        if (c=='.') continue;
        if (symbols.find(c)==std::string_view::npos) throw std::runtime_error("Invalid palette symbol.");
        ++n; sum+=x; last=y; eyes+=c=='E';
    }
    if (!n || n==eyes) throw std::runtime_error("Missing body.");
    if (n==side*side) throw std::runtime_error("Remove the frame background.");
    if (slot<names.size() && !eyes) throw std::runtime_error("Needs state eyes in #FFD43B.");
    if (slot>=names.size() && eyes) policy.warn("Reserve E for monsters. Use #FFD46E for trim.");
    constexpr int anchors[count]={18,18,19,18,18,15,16,18,18,18,19,18};
    if (last!=anchors[slot]) policy.warn("Bottom row is "+std::to_string(last)+
        ". Align to row "+std::to_string(anchors[slot])+" on the 0-19 grid.");
    if (std::abs(double(sum)/n-9.5)>(slot==knight?1.0:0.5))
        policy.warn("Center the silhouette horizontally to avoid a jump on mirroring.");
}

void compare_shapes(const Collection& set,ArtReport& report,bool strict) {
    for (std::size_t i=0;i<names.size();++i) for (std::size_t j=0;j<i;++j) {
        if (!report.accepted[i] && !report.accepted[j]) continue;
        int distance=0;
        for (int y=0;y<side;++y) for (int x=0;x<side;++x)
            distance+=(set[i][y][x]=='.')!=(set[j][y][x]=='.');
        if (distance<32) (strict?report.errors:report.notes).push_back(
            std::string(names[i])+" and "+std::string(names[j])+" differ in "+std::to_string(distance)+
            " silhouette cells. Use at least 32.");
    }
}
Drawing decode(const fs::path& file,Policy& policy) {
    const auto size=fs::file_size(file);
    if (!size || size>1024*1024) throw std::runtime_error("Use a nonempty export of at most 1 MiB.");
    Bytes data(static_cast<std::size_t>(size));
    std::ifstream stream(file,std::ios::binary);
    if (!stream.read(reinterpret_cast<char*>(data.data()),std::streamsize(size)))
        throw std::runtime_error("Could not read file.");
    if (lower(file.extension().string())==".png") return read_png(data,policy);
    return read_svg(std::string(data.begin(),data.end()),policy);
}
std::string normalized(const fs::path& file) {
    auto name=lower(file.stem().string());
    std::replace(name.begin(),name.end(),' ','-');
    std::replace(name.begin(),name.end(),'_','-');
    if (name.size()>3 && name[name.size()-3]=='@' && name.back()=='x' &&
        name[name.size()-2]>='1' && name[name.size()-2]<='8') name.resize(name.size()-3);
    return name;
}
void index_file(const fs::path& file,Files& files,ArtReport& report,bool strict) {
    auto ext=lower(file.extension().string());
    if (ext!=".png" && ext!=".svg") return;
    auto name=normalized(file);
    for (std::size_t i=0;i<count;++i) if (name==slot_name(i)) {
        files[i].push_back(file);
        return;
    }
    (strict?report.errors:report.notes).push_back(file.filename().string()+": unknown character name.");
}
void load_files(const fs::path& source,Collection& set,ArtReport& report,bool strict) {
    Files files;
    if (fs::is_directory(source)) {
        for (auto& entry:fs::directory_iterator(source))
            if (entry.is_regular_file()) index_file(entry.path(),files,report,strict);
    } else if (fs::is_regular_file(source)) index_file(source,files,report,strict);
    else throw std::runtime_error("No file or directory at "+source.string());
    for (std::size_t i=0;i<count;++i) {
        auto& list=files[i];
        const auto name=std::string(slot_name(i));
        if (list.empty()) {
            if (strict && i<names.size()) report.errors.push_back("Missing "+name+".");
            continue;
        }
        if (list.size()>1) {
            if (strict) { report.errors.push_back(name+": supply only one PNG or SVG."); continue; }
            // A readable SVG retains layer semantics. Try PNG if SVG fails.
            std::sort(list.begin(),list.end(),[](const auto& a,const auto& b) {
                bool x=lower(a.extension().string())==".svg",y=lower(b.extension().string())==".svg";
                return x==y?a<b:x;
            });
            report.notes.push_back(name+": multiple files. Using the first valid SVG, then PNG.");
        }
        for (auto& path:list) {
            auto label=path.filename().string()+": ";
            try {
                Policy policy{strict,{}};
                auto candidate=decode(path,policy);
                validate(candidate,i,policy);
                for (auto& note:policy.notes) report.notes.push_back(label+note);
                set[i]=candidate;
                report.accepted[i]=true;
                break;
            } catch (const std::exception& e) { report.errors.push_back(label+e.what()); }
        }
        if (!report.accepted[i] && !strict) report.notes.push_back(name+": using the built-in drawing.");
    }
}
}

int ArtReport::loaded() const { return int(std::count(accepted.begin(),accepted.end(),true)); }
void ArtReport::print(std::ostream& out, bool rows) const {
    for (auto& s:notes) out<<"Note: "<<s<<'\n';
    for (auto& s:errors) out<<"Error: "<<s<<'\n';
    if (rows) for (std::size_t i=0;i<accepted.size();++i) if (accepted[i]) {
        out<<"# "<<monster_art::slot_name(i)<<'\n';
        auto sprite=i==monster_art::knight?art.knight():i==monster_art::exit_slot?art.exit():art.sprite(int(i));
        for (auto row:sprite) out<<row<<'\n';
    }
    out<<loaded()<<" drawing(s) accepted, "<<errors.size()<<" error(s).\n";
}

ArtReport ArtLoader::read(const fs::path& source,bool strict) {
    using namespace monster_art;
    ArtReport report;
    Collection candidate=embedded();
    try {
        if (!fs::is_directory(source) && lower(source.extension().string())==".fig") {
#ifdef MAZERUNNER_FIGMA
            for (std::size_t i=0;i<names.size();++i) for (auto& row:candidate[i]) row.fill('.');
            decode_frames(read_canvas(source),candidate);
            for (std::size_t i=0;i<names.size();++i) {
                Policy policy{strict,{}};
                try { validate(candidate[i],i,policy); }
                catch(const std::exception& e) { throw std::runtime_error(std::string(names[i])+": "+e.what()); }
                for (auto& note:policy.notes) report.notes.push_back(std::string(names[i])+": "+note);
            }
            std::fill_n(report.accepted.begin(),names.size(),true);
#else
            throw std::runtime_error("Direct .fig import is disabled. Export PNG or SVG or enable MAZERUNNER_FIGMA.");
#endif
        } else load_files(source,candidate,report,strict);
        if (!report.loaded() && report.errors.empty()) report.errors.push_back("No recognized artwork found.");
        compare_shapes(candidate,report,strict);
    } catch (const std::exception& e) { report.errors.push_back(e.what()); }
    if (strict && !report.errors.empty()) report.accepted.fill(false);
    if (report.loaded()) report.art.drawings=std::make_shared<const Collection>(std::move(candidate));
    return report;
}

MonsterArt MonsterArt::load(const fs::path& source) {
    auto report=ArtLoader::read(source,true);
    if (!report.ok()) {
        std::ostringstream problems;
        report.print(problems);
        throw std::runtime_error(problems.str());
    }
    return report.art;
}

fs::path ArtLoader::discover(const char* executable) {
    if (auto env=std::getenv("MAZERUNNER_ART");env && *env) return env;
    std::error_code ec;
    auto exe=fs::read_symlink("/proc/self/exe",ec);
    if (ec) exe=fs::absolute(executable,ec);
    // Search from the working directory and common project build locations.
    auto dir=exe.parent_path();
    for (const auto& base:{fs::path("."),dir,dir.parent_path(),dir.parent_path().parent_path(),
                          dir.parent_path().parent_path().parent_path()}) {
        auto path=base/"assets"/"sprites";
        if (!fs::is_directory(path,ec)) continue;
        for (fs::directory_iterator it(path,ec),end;!ec && it!=end;it.increment(ec)) {
            auto ext=monster_art::lower(it->path().extension().string());
            if (ext==".png" || ext==".svg") return path;
        }
    }
    return {};
}
