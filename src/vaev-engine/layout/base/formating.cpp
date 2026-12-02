export module Vaev.Engine:layout.formating;

import :layout.box;
import :layout.input;
import :layout.output;

using namespace Karm;

namespace Vaev::Layout {

struct FormatingContext {
    virtual ~FormatingContext() = default;

    virtual void build(Box&) {};

    virtual Output run(Box& box, Input input, usize startAt, Opt<usize> stopAt) = 0;
};

} // namespace Vaev::Layout
