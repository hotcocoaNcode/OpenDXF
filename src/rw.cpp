//
// Created by Ember Lee on 11/26/26.
//

#include "rw.h"
#include "tinyfiledialogs/tinyfiledialogs.h"
#include "drw_interface.h"
#include "libdxfrw.h"
#include <string>
#include <vector>
#include <iostream>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace opendxf::rw {

    const char* filter = "*.dxf";

    // ---- Read side: collect entities from libdxfrw ----
    class DXFReader : public DRW_Interface {
    public:
        std::vector<object> entities;

        DXFReader() {}
        ~DXFReader() override {}

        // Only implement what we care about (rest throw)
        void addPoint(const DRW_Point& data) override {
            entities.push_back({POINT, {vec2{static_cast<float>(data.basePoint.x), static_cast<float>(data.basePoint.y)}}});
        }

        void addLine(const DRW_Line& data) override {
            if (data.basePoint.x == data.secPoint.x && data.basePoint.y == data.secPoint.y) return; // skip zero-length
            entities.push_back({LINE, {
                vec2{static_cast<float>(data.basePoint.x), static_cast<float>(data.basePoint.y)},
                vec2{static_cast<float>(data.secPoint.x),   static_cast<float>(data.secPoint.y)}
            }});
        }

        void addLWPolyline(const DRW_LWPolyline& data) override {
            std::vector<vec2> verts;
            verts.reserve(data.vertlist.size());
            for (auto* v : data.vertlist) {
                verts.push_back({static_cast<float>(v->x), static_cast<float>(v->y)});
            }
            entities.push_back({POLYLINE, std::move(verts)});
        }

        void addPolyline(const DRW_Polyline& data) override {
            std::vector<vec2> verts;
            verts.reserve(data.vertlist.size());
            for (auto* v : data.vertlist) {
                verts.push_back({static_cast<float>(v->basePoint.x), static_cast<float>(v->basePoint.y)});
            }
            if (!verts.empty()) {
                entities.push_back({POLYLINE, std::move(verts)});
            }
        }

        // Boilerplate: do nothing for everything else
        void addHeader(const DRW_Header*) override {}
        void addLType(const DRW_LType&) override {}
        void addLayer(const DRW_Layer&) override {}
        void addDimStyle(const DRW_Dimstyle&) override {}
        void addVport(const DRW_Vport&) override {}
        void addTextStyle(const DRW_Textstyle&) override {}
        void addAppId(const DRW_AppId&) override {}
        void addBlock(const DRW_Block&) override {}
        void endBlock() override {}
        void setBlock(int) override {}
        void addRay(const DRW_Ray&) override {}
        void addXline(const DRW_Xline&) override {}

        void addCircle(const DRW_Circle& data) override {
            float cx = static_cast<float>(data.basePoint.x);
            float cy = static_cast<float>(data.basePoint.y);
            float r = static_cast<float>(data.radious);
            entities.push_back({CIRCLE, {
                vec2{cx, cy},        // center
                vec2{cx + r, cy}     // radius handle (point on circumference)
            }});
        }

        void addArc(const DRW_Arc& data) override {
            float cx = static_cast<float>(data.basePoint.x);
            float cy = static_cast<float>(data.basePoint.y);
            float r = static_cast<float>(data.radious);
            float sa = static_cast<float>(data.staangle);
            float ea = static_cast<float>(data.endangle);
            entities.push_back({ARC, {
                vec2{cx, cy},
                vec2{cx + r * cosf(sa), cy + r * sinf(sa)},  // start point
                vec2{cx + r * cosf(ea), cy + r * sinf(ea)}   // end point
            }});
        }

        void addEllipse(const DRW_Ellipse& data) override {
            float cx = static_cast<float>(data.basePoint.x);
            float cy = static_cast<float>(data.basePoint.y);
            float mx = static_cast<float>(data.secPoint.x);
            float my = static_cast<float>(data.secPoint.y);
            float majorLen = sqrtf(mx * mx + my * my);
            float minorLen = majorLen * static_cast<float>(data.ratio);
            float cosA = mx / majorLen;
            float sinA = my / majorLen;
            // Major axis endpoint (rotated)
            vec2 majorEnd = {cx + majorLen * cosA, cy + majorLen * sinA};
            // Minor axis endpoint (rotated 90° from major)
            vec2 minorEnd = {cx - minorLen * sinA, cy + minorLen * cosA};
            entities.push_back({ELLIPSE, {
                vec2{cx, cy},        // center
                majorEnd,            // major axis endpoint
                minorEnd             // minor axis endpoint
            }});
        }

        void addSpline(const DRW_Spline*) override {}
        void addKnot(const DRW_Entity&) override {}
        void addInsert(const DRW_Insert&) override {}
        void addTrace(const DRW_Trace&) override {}
        void add3dFace(const DRW_3Dface&) override {}
        void addSolid(const DRW_Solid&) override {}
        void addMText(const DRW_MText&) override {}
        void addText(const DRW_Text&) override {}
        void addDimAlign(const DRW_DimAligned*) override {}
        void addDimLinear(const DRW_DimLinear*) override {}
        void addDimRadial(const DRW_DimRadial*) override {}
        void addDimDiametric(const DRW_DimDiametric*) override {}
        void addDimAngular(const DRW_DimAngular*) override {}
        void addDimAngular3P(const DRW_DimAngular3p*) override {}
        void addDimOrdinate(const DRW_DimOrdinate*) override {}
        void addLeader(const DRW_Leader*) override {}
        void addHatch(const DRW_Hatch*) override {}
        void addViewport(const DRW_Viewport&) override {}
        void addImage(const DRW_Image*) override {}
        void linkImage(const DRW_ImageDef*) override {}
        void addComment(const char*) override {}
        void writeHeader(DRW_Header&) override {}
        void writeBlocks() override {}
        void writeBlockRecords() override {}
        void writeEntities() override {}
        void writeLTypes() override {}
        void writeLayers() override {}
        void writeTextstyles() override {}
        void writeVports() override {}
        void writeDimstyles() override {}
        void writeAppId() override {}
    };

    class DXFWriter : public DRW_Interface {
    public:
        const object* objects;
        unsigned int count;
        dxfRW* dxf;

        DXFWriter(const object* objs, unsigned int cnt, dxfRW* dw)
            : objects(objs), count(cnt), dxf(dw) {}

        void addHeader(const DRW_Header*) override {}
        void addLType(const DRW_LType&) override {}
        void addLayer(const DRW_Layer&) override {}
        void addDimStyle(const DRW_Dimstyle&) override {}
        void addVport(const DRW_Vport&) override {}
        void addTextStyle(const DRW_Textstyle&) override {}
        void addAppId(const DRW_AppId&) override {}
        void addBlock(const DRW_Block&) override {}
        void endBlock() override {}
        void setBlock(int) override {}
        void addPoint(const DRW_Point&) override {}
        void addLine(const DRW_Line&) override {}
        void addLWPolyline(const DRW_LWPolyline&) override {}
        void addRay(const DRW_Ray&) override {}
        void addXline(const DRW_Xline&) override {}
        void addArc(const DRW_Arc&) override {}
        void addCircle(const DRW_Circle&) override {}
        void addEllipse(const DRW_Ellipse&) override {}
        void addPolyline(const DRW_Polyline&) override {}
        void addSpline(const DRW_Spline*) override {}
        void addKnot(const DRW_Entity&) override {}
        void addInsert(const DRW_Insert&) override {}
        void addTrace(const DRW_Trace&) override {}
        void add3dFace(const DRW_3Dface&) override {}
        void addSolid(const DRW_Solid&) override {}
        void addMText(const DRW_MText&) override {}
        void addText(const DRW_Text&) override {}
        void addDimAlign(const DRW_DimAligned*) override {}
        void addDimLinear(const DRW_DimLinear*) override {}
        void addDimRadial(const DRW_DimRadial*) override {}
        void addDimDiametric(const DRW_DimDiametric*) override {}
        void addDimAngular(const DRW_DimAngular*) override {}
        void addDimAngular3P(const DRW_DimAngular3p*) override {}
        void addDimOrdinate(const DRW_DimOrdinate*) override {}
        void addLeader(const DRW_Leader*) override {}
        void addHatch(const DRW_Hatch*) override {}
        void addViewport(const DRW_Viewport&) override {}
        void addImage(const DRW_Image*) override {}
        void linkImage(const DRW_ImageDef*) override {}
        void addComment(const char*) override {}

        void writeHeader(DRW_Header&) override {
            // version is passed to dxfRW.write() separately
        }

        void writeEntities() override {
            for (unsigned int i = 0; i < count; i++) {
                const auto& obj = objects[i];
                if (obj.type == LINE && obj.vertices.size() >= 2) {
                    DRW_Line ent;
                    ent.basePoint.x = obj.vertices[0].x;
                    ent.basePoint.y = obj.vertices[0].y;
                    ent.basePoint.z = 0;
                    ent.secPoint.x  = obj.vertices[1].x;
                    ent.secPoint.y  = obj.vertices[1].y;
                    ent.secPoint.z  = 0;
                    dxf->writeLine(&ent);
                } else if (obj.type == POINT && obj.vertices.size() >= 1) {
                    DRW_Point ent;
                    ent.basePoint.x = obj.vertices[0].x;
                    ent.basePoint.y = obj.vertices[0].y;
                    ent.basePoint.z = 0;
                    dxf->writePoint(&ent);
                } else if (obj.type == POLYLINE && obj.vertices.size() >= 2) {
                    DRW_LWPolyline ent;
                    for (const auto& v : obj.vertices) {
                        DRW_Vertex2D dv;
                        dv.x = v.x;
                        dv.y = v.y;
                        ent.addVertex(dv);
                    }
                    dxf->writeLWPolyline(&ent);
                } else if (obj.type == CIRCLE && obj.vertices.size() >= 2) {
                    DRW_Circle ent;
                    ent.basePoint.x = obj.vertices[0].x;
                    ent.basePoint.y = obj.vertices[0].y;
                    ent.basePoint.z = 0;
                    ent.radious = (obj.vertices[1] - obj.vertices[0]).length();
                    dxf->writeCircle(&ent);
                } else if (obj.type == ARC && obj.vertices.size() >= 3) {
                    DRW_Arc ent;
                    ent.basePoint.x = obj.vertices[0].x;
                    ent.basePoint.y = obj.vertices[0].y;
                    ent.basePoint.z = 0;
                    ent.radious = (obj.vertices[1] - obj.vertices[0]).length();
                    ent.staangle = atan2f(obj.vertices[1].y - obj.vertices[0].y, obj.vertices[1].x - obj.vertices[0].x);
                    ent.endangle = atan2f(obj.vertices[2].y - obj.vertices[0].y, obj.vertices[2].x - obj.vertices[0].x);
                    dxf->writeArc(&ent);
                } else if (obj.type == ELLIPSE && obj.vertices.size() >= 3) {
                    DRW_Ellipse ent;
                    ent.basePoint.x = obj.vertices[0].x;
                    ent.basePoint.y = obj.vertices[0].y;
                    ent.basePoint.z = 0;
                    ent.secPoint.x = obj.vertices[1].x - obj.vertices[0].x;
                    ent.secPoint.y = obj.vertices[1].y - obj.vertices[0].y;
                    ent.secPoint.z = 0;
                    float majorLen = (obj.vertices[1] - obj.vertices[0]).length();
                    float minorLen = (obj.vertices[2] - obj.vertices[0]).length();
                    ent.ratio = (majorLen > 0) ? (minorLen / majorLen) : 0.5f;
                    ent.staparam = 0.0;
                    ent.endparam = 2.0 * M_PI;
                    dxf->writeEllipse(&ent);
                }
            }
        }

        void writeBlocks() override {}
        void writeBlockRecords() override {}
        void writeLTypes() override {}
        void writeLayers() override {}
        void writeTextstyles() override {}
        void writeVports() override {}
        void writeDimstyles() override {}
        void writeAppId() override {}
    };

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
        if (!path) return false;

        std::string filepath(path);
        std::string filename = filepath.substr(filepath.find_last_of("/\\") + 1);
        get_current_file_name() = filename;
        get_document().clear();

        DXFReader reader;
        dxfRW dxf(filepath.c_str());
        if (!dxf.read(&reader, false)) {
            std::cerr << "Failed to read DXF file" << std::endl;
            return false;
        }

        get_document() = std::move(reader.entities);
        return true;
    }

    bool write(const object* objects, unsigned int count) {
        const char* path = tinyfd_saveFileDialog(
            "Save file", get_current_file_name().c_str(), 1, &filter, "DXF file");
        if (!path) return false;

        dxfRW dxf(path);
        dxf.setBinary(false);
        DXFWriter writer(objects, count, &dxf);
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cerr << "Failed to write DXF file" << std::endl;
            return false;
        }
        std::string filepath(path);
        std::string filename = filepath.substr(filepath.find_last_of("/\\") + 1);
        get_current_file_name() = filename; // feels right
        return true;
    }
}