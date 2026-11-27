//
// Created by Ember Lee on 11/26/26.
//

#include "rw.h"
#include "tinyfiledialogs/tinyfiledialogs.h"
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <iomanip>

namespace opendxf::rw {
    const char* filter = "*.dxf";

    void reset() {
        if (get_document().empty()) {
            get_current_file_name() = "drawing.dxf";
        } else {
            const char* title = "OpenDXF - New Drawing";
            const char* message = "Current drawing will not be saved. Are you sure you want to continue?";
            if (tinyfd_messageBox(title, message, "okcancel", "question", 1) == 1) {
                get_current_file_name() = "drawing.dxf";
                get_document().clear();
            }
        }
    }

    bool read() {
        const char* path = tinyfd_openFileDialog(
            "Open file", nullptr, 1, &filter, "DXF file", false);
        if (path) {
            std::string filepath(path);
            std::cout << "file: " << filepath << std::endl;
            std::string filename = filepath.substr(filepath.find_last_of("/\\") + 1);
            get_current_file_name() = filename;
            get_document().clear();
            //TODO: read file and parse it into objects
            return true;
        }
        return false;
    }

    bool write(const object* objects, unsigned int count) {
        std::string filename = get_current_file_name();
        const char* path = tinyfd_saveFileDialog(
            "Save file", filename.c_str(), 1, &filter, "DXF file");
        if (!path) return false;

        std::ofstream out(path);
        if (!out) return false;

        /*
        unsigned int handle = 1;
        auto writeHeader = [&]() {
            out << "  9\n$ACADVER\n  100\nAc1009\n";
            out << "  9\n$HANDSEED\n  5\n";
            out << std::hex << std::uppercase << std::setfill('0');
            for (int i = 0; i < 4; i++) {
                if (handle < 16) out << "0";
                else if (handle < 256) out << "00";
                else if (handle < 4096) out << "0";
                out << std::hex << handle++;
            }
            out << std::dec << std::setfill(' ') << "\n";
        };

        out << "0\nSECTION\n  2\nHEADER\n";
        writeHeader();
        out << "  0\nENDSEC\n";

        out << "0\nSECTION\n  2\nTABLES\n";
        out << "  0\nTABLE\n  2\nLAYER\n  70\n1\n";
        out << "  0\nLAYER\n  2\n0\n  70\n0\n  62\n7\n  6\nBYLAYER\n";
        out << "  0\nENDTAB\n  0\nENDTAB\n";
        out << "  0\nENDSEC\n";

        out << "0\nSECTION\n  2\nENTITIES\n";
        out << std::fixed << std::setprecision(8);
        for (unsigned int i = 0; i < count; i++) {
            const auto& obj = objects[i];
            out << "  0\nLINE\n  5\n";
            out << std::hex << std::uppercase << std::setfill('0');
            if (handle < 16) out << "000";
            else if (handle < 256) out << "00";
            else if (handle < 4096) out << "0";
            out << std::hex << handle++;
            out << std::dec << std::setfill(' ') << "\n";
            out << " 100\nAcDbEntity\n  8\n0\n";
            out << " 100\nAcDbLine\n";
            out << " 10\n" << obj.pos_a.x << "\n";
            out << " 20\n" << obj.pos_a.y << "\n";
            out << " 30\n0.0\n";
            out << " 11\n" << obj.pos_b.x << "\n";
            out << " 21\n" << obj.pos_b.y << "\n";
            out << " 31\n0.0\n";
        }
        out << "  0\nENDSEC\n0\nEOF\n";
        */
        return true;
    }
}