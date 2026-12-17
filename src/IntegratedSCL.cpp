
#include "IntegratedSCL.hpp"

using namespace geode::prelude;

std::vector<IDListDemon> IntegratedSCL::scl;
std::vector<IDListDemon> IntegratedSCL::legacy;
bool IntegratedSCL::sclLoaded = false;

namespace {
    struct SCLLoadState {
        std::vector<std::string> slugs;
        size_t index = 0;

        Function<void()> success;
        CopyableFunction<void(int)> failure;
    };

    void loadNextSCLLevel(
        TaskHolder<web::WebResponse>& listener,
        std::shared_ptr<SCLLoadState> state
    ) {
        if (state->index >= state->slugs.size()) {
            IntegratedSCL::sclLoaded = true;
            state->success();
            return;
        }

        auto slug = state->slugs[state->index];
        auto position = static_cast<int>(state->index + 1);

        auto url =
            "https://thespamchallengelist.pages.dev/data/" +
            slug + ".json";

        listener.spawn(
            web::WebRequest().get(url),
            [&listener, state, slug, position](web::WebResponse res) {
                if (!res.ok()) {
                    state->failure(res.code());
                    return;
                }

                auto body = res.string();
                if (!body) {
                    state->failure(0);
                    return;
                }

                auto parsed = matjson::parse(body.unwrap());
                if (!parsed) {
                    state->failure(0);
                    return;
                }

                auto level = std::move(parsed).unwrap();

                auto id = level.get<int>("id");
                auto name = level.get<std::string>("name");

                if (id.isOk() && name.isOk()) {
                    IDListDemon demon(
                        id.unwrap(),
                        position,
                        std::move(name).unwrap()
                    );

                    demon.slug = slug;

                    if (position < 200) {
                        IntegratedSCL::legacy.push_back(std::move(demon));
                    } else {
                        IntegratedSCL::scl.push_back(std::move(demon));
                    }
                }

                state->index++;
                loadNextSCLLevel(listener, state);
            }
        );
    }
}

void IntegratedSCL::loadSCL(
    TaskHolder<web::WebResponse>& listener,
    Function<void()> success,
    CopyableFunction<void(int)> failure
) {
    auto state = std::make_shared<SCLLoadState>();

    state->success = std::move(success);
    state->failure = std::move(failure);

    scl.clear();
    legacy.clear();
    sclLoaded = false;

    listener.spawn(
        web::WebRequest().get(
            "https://thespamchallengelist.pages.dev/data/_list.json"
        ),
        [&listener, state](web::WebResponse res) {
            if (!res.ok()) {
                state->failure(res.code());
                return;
            }

            auto body = res.string();
            if (!body) {
                state->failure(0);
                return;
            }

            auto parsed = matjson::parse(body.unwrap());
            if (!parsed) {
                state->failure(0);
                return;
            }

            auto root = std::move(parsed).unwrap();
            auto array = root.asArray();

            if (!array.isOk()) {
                state->failure(0);
                return;
            }

            for (auto const& item : array.unwrap()) {
                auto slug = item.asString();

                if (slug.isOk()) {
                    state->slugs.push_back(slug.unwrap());
                }
            }

            loadNextSCLLevel(listener, state);
        }
    );
}
