#include <cstring>
#include <fstream>
#include "nx/Title.hpp"
#include "utils/Utils.hpp"

namespace NX {
    // Reads the placeholder icon from romfs into a newly malloc'd buffer
    static u8 * loadNoIcon(u32 & size) {
        std::ifstream file("romfs:/icon/no_icon.jpg", std::ios::binary);
        file.unsetf(std::ios::skipws);
        file.seekg(0, std::ios::end);
        size = file.tellg();
        file.seekg(0, std::ios::beg);

        u8 * ptr = static_cast<u8 *>(malloc(size));
        u8 byte;
        size_t pos = 0;
        while (file >> byte && pos < size) {
            ptr[pos] = byte;
            pos++;
        }
        return ptr;
    }

    Title::Title(TitleID titleID, bool installed) {
        this->titleID_ = titleID;
        this->is_installed = installed;
        this->name_ = "";
        this->ptr = nullptr;
        this->size = 0;

        // Get name and icon (fall back to the cache if the content isn't available,
        // e.g. a forwarder/game that has since been deleted)
        NsApplicationControlData data;
        NacpLanguageEntry * lang = nullptr;
        size_t nacp_size = 0;
        Result rc = nsGetApplicationControlData(NsApplicationControlSource_Storage, this->titleID_, &data, sizeof(NsApplicationControlData), &nacp_size);
        if (R_FAILED(rc)) {
            rc = nsGetApplicationControlData(NsApplicationControlSource_CacheOnly, this->titleID_, &data, sizeof(NsApplicationControlData), &nacp_size);
        }
        if (R_SUCCEEDED(rc)){
            // Get name
            rc = nacpGetLanguageEntry(&data.nacp, &lang);
            if (R_SUCCEEDED(rc) && lang != nullptr){
                this->name_ = std::string(lang->name);
            }

            // Get icon
            if (nacp_size > sizeof(data.nacp)) {
                this->size = nacp_size - sizeof(data.nacp);
                this->ptr = (u8 *) malloc(this->size);
                memcpy(this->ptr, data.icon, this->size);
            }
        }

        // Make sure the title is still identifiable if no metadata could be read
        if (this->name_.empty()) {
            this->name_ = Utils::formatHexString(this->titleID_);
        }
        if (this->ptr == nullptr) {
            this->ptr = loadNoIcon(this->size);
        }
    }

    Title::Title(const TitleID titleID, const std::string & name) {
        this->titleID_ = titleID;
        this->is_installed = false;
        this->name_ = name;

        // Load in image
        this->ptr = loadNoIcon(this->size);
    }

    TitleID Title::titleID() {
        return this->titleID_;
    }

    bool Title::isInstalled() {
        return this->is_installed;
    }

    std::string Title::name() {
        return this->name_;
    }

    u8 * Title::imgPtr() {
        return this->ptr;
    }

    u32 Title::imgSize() {
        return this->size;
    }

    Title::~Title() {
        if (this->ptr != nullptr) {
            free(this->ptr);
        }
    }
};
