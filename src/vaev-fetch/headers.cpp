export module Vaev.Fetch:headers;

import Karm.Core;
import Vaev.Idl;
using namespace Karm;

namespace Vaev::Fetch {

// https://fetch.spec.whatwg.org/#typedefdef-headersinit
export using HeadersInit = Map<Idl::BytesString, Idl::BytesString>;

} // namespace Vaev::Fetch
