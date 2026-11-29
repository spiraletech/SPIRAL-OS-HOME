#include "home/guff_home_cartridge.hpp"
#include "home/hakui_adapter.hpp"
#include "guff/sha256.hpp"
#include "guff/clubhouse.hpp"
#include "guff/forge.hpp"
#include "guff/session_journal.hpp"
#include "glyph.hpp"
#include <sstream>
#include <ctime>
#include <string_view>
#include <optional>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
int fail(const char* reason) {
    std::cerr << "[PROBE] REJECTED | " << reason << '\n';
    return 1;
}
}

int run_task(const char* filename, const char* digest, bool observe_only, glyph::Log& out) {
    using namespace home;
    std::string expected = digest;
    if (!guff::is_sha256(expected)) return fail("invalid expected digest");
    std::transform(expected.begin(), expected.end(), expected.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const std::filesystem::path artifact{filename};
    // Only this compiled-in, read-only operation is registered. No command
    // strings or model output are interpreted as executable instructions.
    guff::ClubhouseRegistry clubhouse;
    guff::SlotManifest slot;
    slot.slot_name = "home.foundry.artifact-integrity";
    slot.display_name = "Artifact integrity";
    slot.version = "1.0.0";
    slot.kind = guff::SlotKind::Tool;
    slot.transport = guff::SlotTransport::InProcess;
    slot.entrypoint = "inprocess://home/artifact-integrity";
    slot.capabilities = {guff::SlotCapability::GenericTool};
    slot.allowed_layers = {guff::RealityLayer::Project};
    slot.required_permissions = {"artifact:read"};
    slot.max_payload_bytes = 8192;
    if (!clubhouse.register_slot(slot)) return fail("could not register verification slot");

    guff::ForgeExecutionRequest request;
    request.payload = expected + "\n" + std::string(filename);
    request.invocation.invocation_id = "home-foundry-integrity-001";
    request.invocation.slot_id = slot.slot_name;
    request.invocation.capability = guff::SlotCapability::GenericTool;
    request.invocation.layer = guff::RealityLayer::Project;
    request.invocation.input_sha256 = guff::sha256(request.payload);
    request.invocation.payload_bytes = request.payload.size();
    if (!observe_only) request.invocation.permission_tokens = {"artifact:read"};
    request.budget.max_wall_time_ms = 10000;
    request.budget.max_output_bytes = 128;

    std::optional<std::string> actual;
    bool invoked = false;
    out.add(glyph::Code::TaskStart, "local artifact integrity check");
    guff::ForgeAdapter forge{clubhouse};
    const auto execution = forge.execute(request,
        [&](const guff::SlotManifest& resolved, const guff::ForgeExecutionRequest& input,
            guff::ForgeOutputSink& output) {
            invoked = true;
            guff::ForgeExecutorReport report;
            report.completed = true;
            report.exit_code = 1;
            if (resolved.immutable_id() != slot.immutable_id() ||
                input.payload != request.payload) return report;
            std::error_code ec;
            if (!std::filesystem::is_regular_file(artifact, ec) || ec) return report;
            // Bound ordinary inputs; this is not a sandbox or hard I/O deadline.
            const auto bytes = std::filesystem::file_size(artifact, ec);
            if (ec || bytes > 64ULL * 1024ULL * 1024ULL) return report;
            actual = guff::sha256_file(artifact);
            if (!actual || *actual != expected || !output.write(*actual)) return report;
            report.exit_code = 0;
            return report;
        });
    if (observe_only) {
        if (invoked || execution.invocation_status != guff::InvocationStatus::PermissionMissing)
            return fail("permission gate did not fail closed");
        return fail("PERMISSION_DENIED_BEFORE_EXECUTION");
    }
    if (!execution.succeeded() || !invoked || !actual || *actual != expected ||
        execution.output_truncated || execution.captured_output_sha256 != guff::sha256(*actual))
        return fail("FORGE rejected artifact task or evidence mismatch");

    // A digest match is evidence of integrity against the supplied value only,
    // not proof of a successful software build, signature, or release readiness.
    VersionedWorld world{WorldId{2601}};
    GuffHomeGrant grant{};
    grant.principal = "home-foundry";
    grant.capabilities = {GuffHomeCapability::CreateEntity};
    grant.max_operations_per_proposal = 1;
    GuffHomeCartridge cartridge{world, grant};
    GuffHomeProposal proposal{};
    proposal.id = WorldTransactionId{1};
    proposal.expected_revision = cartridge.context().revision;
    proposal.principal = grant.principal;
    proposal.rationale = "Local artifact bytes match the operator-supplied SHA-256: " + *actual;
    EntityCreateInfo info{};
    info.kind = EntityKind::Prop;
    info.archetype = "foundry.artifact-integrity-match";
    info.display_name = "Artifact integrity match";
    proposal.operations = {TxCreateEntity{info}};
    const auto result = cartridge.submit(proposal);
    if (!result.ok()) return fail("HOME rejected typed consequence");

    const auto frame = HakuiAdapter{world}.project();
    if (frame.revision != result.value().receipt.to_revision ||
        frame.bodies.size() != 1 ||
        frame.bodies.front().archetype != info.archetype)
        return fail("HAKUI projection does not match canonical receipt");

    // Negative control: replay a stale operation; HOME must not advance.
    if (cartridge.submit(proposal).ok() || world.revision() != frame.revision)
        return fail("stale proposal was not rejected");

    out.add(glyph::Code::ForgeAccepted, "wall_ms=" + std::to_string(execution.wall_time_ms));
    out.add(glyph::Code::ArtifactMatch, *actual);
    out.add(glyph::Code::HomeCommit, "canonical consequence accepted");
    out.add(glyph::Code::FrameReady, std::to_string(frame.bodies.size()) + " body");
    out.add(glyph::Code::StaleReplayRejected);
    out.add(glyph::Code::Presentation);
    return 0;
}

namespace {
std::string utc_now() {
    const auto now = std::time(nullptr);
    const auto* utc = std::gmtime(&now); // single-thread CLI
    char buffer[32]{};
    if (!utc || std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", utc) == 0)
        return {};
    return buffer;
}
bool valid_mission(std::string_view id) {
    return !id.empty() && id.size() <= 96 &&
        std::all_of(id.begin(), id.end(), [](unsigned char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        });
}
int inspect_journal(const char* filename, glyph::Log& out) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(filename, ec) || ec)
        return fail("journal does not exist or is not a regular file");
    const guff::SessionJournal journal{filename};
    const auto inspection = journal.inspect();
    if (!inspection.healthy) return fail("JOURNAL_INTEGRITY_ERROR");
    out.add(glyph::Code::JournalRecords, std::to_string(inspection.records) +
        " INTERRUPTED=" + std::to_string(inspection.interrupted.size()) + " HEAD=" + inspection.head_sha256);
    for (const auto& entry : inspection.interrupted)
        out.add(glyph::Code::HumanDecision, entry.correlation_id);
    return 0;
}
}

int dispatch(int argc, char** argv, glyph::Log& out) {
    if (argc == 3 && std::string_view(argv[1]) == "--inspect-journal")
        return inspect_journal(argv[2], out);
    const bool observe_only = (argc == 4 || argc == 8) &&
        std::string_view(argv[argc-1]) == "--observe-only";
    const bool journaled = (argc == 7 || argc == 8) &&
        std::string_view(argv[3]) == "--journal" &&
        std::string_view(argv[5]) == "--mission" && (argc == 7 || observe_only);
    if (!journaled && argc != 3 && !(argc == 4 && observe_only)) {
        std::cerr << "Usage: ethertech-home-foundry <artifact-file> <expected-sha256>"
                     " [--journal <path> --mission <id>] [--observe-only]\n"
                     "       ethertech-home-foundry --inspect-journal <path>\n";
        return 2;
    }
    if (!journaled) return run_task(argv[1], argv[2], observe_only, out);

    const std::string mission = argv[6];
    if (!valid_mission(mission)) return fail("invalid mission id");
    const std::filesystem::path artifact{argv[1]}, journal_path{argv[4]};
    std::error_code ec;
    if (std::filesystem::exists(journal_path, ec)) {
        if (ec || !std::filesystem::is_regular_file(journal_path, ec) || ec)
            return fail("journal must be a regular file");
        if (std::filesystem::equivalent(artifact, journal_path, ec))
            return fail("journal cannot alias the artifact");
        // equivalent may set an error for a missing artifact; that is handled by the task.
    } else if (ec) return fail("journal path unavailable");

    guff::SessionJournal journal{journal_path};
    const auto inspection = journal.inspect();
    if (!inspection.healthy) return fail("JOURNAL_INTEGRITY_ERROR");
    if (!inspection.interrupted.empty()) return fail("INTERRUPTED_MISSION_REQUIRES_HUMAN_DECISION");

    // The mission identifier is unique within this single-writer journal.
    // The request digest binds the exact CLI inputs without recording their raw paths.
    const std::string request = guff::sha256(argv[1]) + guff::sha256(argv[2]) +
        (observe_only ? "observe" : "execute");
    guff::JournalBegin begin{};
    begin.session_id = "guff:session:sha256:" + guff::sha256("home-foundry:" + mission);
    begin.correlation_id = mission;
    begin.request_sha256 = guff::sha256(request);
    begin.recorded_at_utc = utc_now();
    const auto opened = journal.begin(begin);
    if (!opened.ok()) return fail("JOURNAL_BEGIN_REJECTED");
    out.add(glyph::Code::MissionBegin, mission);

    glyph::Log evidence;
    const int result = run_task(argv[1], argv[2], observe_only, evidence);
    guff::JournalTerminal terminal{};
    terminal.kind = result == 0 ? guff::JournalRecordKind::Commit : guff::JournalRecordKind::Abort;
    terminal.session_id = begin.session_id;
    terminal.correlation_id = begin.correlation_id;
    terminal.request_sha256 = begin.request_sha256;
    terminal.terminal_status = result == 0 ? "ARTIFACT_INTEGRITY_MATCH" : "TASK_REJECTED";
    terminal.audit_sha256 = guff::sha256(begin.request_sha256 + "\n" +
        terminal.terminal_status + "\n" + evidence.canonical());
    terminal.recorded_at_utc = utc_now();
    const auto closed = journal.finish(terminal);
    if (!closed.ok()) return fail("JOURNAL_TERMINAL_REJECTED");
    // Do not publish success markers until the terminal journal append succeeds.
    if (result == 0) out.append(evidence);
    out.add(result == 0 ? glyph::Code::MissionCommit : glyph::Code::MissionAbort,
        closed.record_sha256 + " AUDIT=" + terminal.audit_sha256);
    return result;
}

int main(int argc, char** argv) {
    const bool json = argc > 1 && std::string_view(argv[1]) == "--events-jsonl";
    glyph::Log out;
    const int result = dispatch(argc - (json ? 1 : 0), argv + (json ? 1 : 0), out);
    // The default terminal protocol and audit serialization remain stable.
    // JSON is a presentation projection, never an authority source.
    if (json && result != 0) out.add(glyph::Code::Rejected, "exit=" + std::to_string(result));
    out.render(std::cout, json);
    return result;
}
