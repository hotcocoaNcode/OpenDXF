//
// Created by Ember Lee on 11/26/26.
//

#pragma once

#include "opendxf.h"

namespace opendxf::rw {
    bool read();
    bool write(const object* objects, unsigned int count);
}
