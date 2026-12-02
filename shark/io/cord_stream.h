// Copyright (C) 2026 Kumo inc. and its affiliates. All Rights Reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#pragma once

#include <turbo/status/status_macros.h>
#include <turbo/status/result.h>
#include <turbo/log/logging.h>

namespace shark::io {

    class CordOutputStream;
    class CordInputStream;

    static constexpr size_t kStreamZeroFree = 0;
    class CordInputStream {
    public:
       virtual  ~CordInputStream() = default;

        virtual std::string_view peek() = 0
        ;
        virtual void consume(size_t n) = 0;

        [[nodiscard]] virtual size_t has_read() const = 0;

    };

    class MarkRange {
    public:
        ~MarkRange() = default;
        [[nodiscard]] size_t offset() const {
            return _offset;
        }

        [[nodiscard]] size_t length() const {
            return _length;
        }
    private:
        friend class CordOutputStream;
        MarkRange() = default;
        size_t _offset{0};
        size_t _length{0};
    };

    class AutoFillMark {
    public:
        AutoFillMark(CordOutputStream* stream, MarkRange r, const uint8_t*data)
        :_range(r), _data(data) , _stream(stream) {}
        ~AutoFillMark();

        template<bool AutoGiveUp = true>
        turbo::Status commit();

        void give_up();
    private:
        MarkRange _range;
        const uint8_t *_data;
        CordOutputStream *_stream;
    };

    class CordOutputStream {
    public:
        virtual  ~CordOutputStream() = default;

        virtual turbo::Status append(const uint8_t*data, size_t len) = 0;

        virtual turbo::Status pwrite(MarkRange range, const uint8_t*data) = 0;

        virtual turbo::Status reserve(size_t len) = 0;

        [[nodiscard]] virtual size_t has_write()  const = 0;

        virtual turbo::Status advance(size_t n)  = 0;

        turbo::Result<MarkRange> mark_range(size_t n) {
            MarkRange ret;
            ret._length = n;
            ret._offset = has_write();
            TURBO_RETURN_IF_ERROR(advance(n));
            return ret;
        }
    };

    template<bool AutoGiveUp>
   inline  turbo::Status AutoFillMark::commit() {
        auto rs = _stream->pwrite(_range, _data);
        if (!rs.ok() && !AutoGiveUp) {
            return rs;
        }
        _stream = nullptr;
        return rs;
    }

    inline  void AutoFillMark::give_up() {
       _stream = nullptr;
   }

    inline AutoFillMark::~AutoFillMark() {
        KCHECK(_stream)<<"must commit() before leave";
   }

}  // namespace shark::io
