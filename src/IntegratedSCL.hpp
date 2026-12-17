#include <Geode/utils/web.hpp>

struct IDListDemon {
    int id = 0;
    int position = 0;
    std::string name;
    std::string slug;

    bool operator==(const IDListDemon& other) const {
        return id == other.id && position == other.position;
    }
};

namespace IntegratedSCL {
    extern std::vector<IDListDemon> scl;
    extern bool sclLoaded;
    extern std::vector<IDListDemon> scl;
    extern std::vector<IDListDemon> legacy;

    void loadSCL(
        geode::async::TaskHolder<geode::utils::web::WebResponse>&,
        geode::Function<void()>,
        geode::CopyableFunction<void(int)>
    );
}
