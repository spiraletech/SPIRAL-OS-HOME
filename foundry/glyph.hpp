#pragma once
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace glyph {
enum class Code { TaskStart, ForgeAccepted, ArtifactMatch, HomeCommit, FrameReady,
    StaleReplayRejected, Presentation, JournalRecords, HumanDecision, MissionBegin,
    MissionCommit, MissionAbort, Rejected };
struct Style { std::string_view role, code, tone, join; };
inline Style style(Code code) {
    switch (code) {
    case Code::TaskStart: return {"GODSPEED","TASK_START","active"," | "};
    case Code::ForgeAccepted: return {"FORGE","FORGE_ACCEPTED","success"," | "};
    case Code::ArtifactMatch: return {"PROBE","ARTIFACT_MATCH","success"," | "};
    case Code::HomeCommit: return {"HOME","HOME_COMMIT","success"," | "};
    case Code::FrameReady: return {"HAKUI","FRAME_READY","success"," | "};
    case Code::StaleReplayRejected: return {"PROBE","STALE_REPLAY_REJECTED","success",""};
    case Code::Presentation: return {"FORM","PRESENTATION_PENDING","info",""};
    case Code::JournalRecords: return {"HOME","JOURNAL_RECORDS","info","="};
    case Code::HumanDecision: return {"SAELIS","HUMAN_DECISION_REQUIRED","warning"," | "};
    case Code::MissionBegin: return {"HOME","MISSION_BEGIN","active"," | "};
    case Code::MissionCommit: return {"HOME","MISSION_COMMIT","success"," | "};
    case Code::MissionAbort: return {"HOME","MISSION_ABORT","error"," | "};
    case Code::Rejected: return {"PROBE","REJECTED","error"," | "};
    }
    return {"PROBE","UNKNOWN","error"," | "};
}
struct Event { Code code; std::string detail; };
// Operational details currently contain ASCII tokens only. Escape all control
// and non-ASCII bytes so even malformed external bytes cannot inject JSON/lines.
inline std::string escaped(std::string_view value, bool json) {
    constexpr char hex[] = "0123456789abcdef";
    std::string out;
    for (unsigned char c : value) {
        if (c < 32 || c >= 127) {
            if (json) out += "\\u00"; else out += "\\x";
            out += hex[c >> 4]; out += hex[c & 15];
        } else {
            if (json && (c == '"' || c == '\\')) out += '\\';
            out += static_cast<char>(c);
        }
    }
    return out;
}
class Log {
public:
    void add(Code code, std::string detail = {}) { events_.push_back({code, std::move(detail)}); }
    void append(const Log& other) { events_.insert(events_.end(), other.events_.begin(), other.events_.end()); }
    void render(std::ostream& out, bool json = false) const {
        std::size_t sequence = 0;
        for (const auto& e : events_) {
            auto s = style(e.code);
            if (json) {
                out << "{\"schema\":1,\"seq\":" << ++sequence << ",\"role\":\"" << s.role
                    << "\",\"code\":\"" << s.code << "\",\"tone\":\"" << s.tone
                    << "\",\"detail\":\"" << escaped(e.detail, true) << "\"}\n";
            } else if (e.code == Code::Presentation) {
                out << "[FORM] Semantic terminal projection; native city renderer pending\n";
            } else {
                out << '[' << s.role << "] " << s.code;
                if (!e.detail.empty()) out << s.join << escaped(e.detail, false);
                out << '\n';
            }
        }
    }
    std::string canonical() const { std::ostringstream out; render(out); return out.str(); }
private:
    std::vector<Event> events_;
};
} // namespace glyph
