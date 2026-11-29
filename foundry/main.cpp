#include "home/guff_home_cartridge.hpp"
#include "home/hakui_adapter.hpp"
#include "guff/sha256.hpp"
#include "guff/clubhouse.hpp"
#include "guff/forge.hpp"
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

int main(int argc, char** argv) {
    using namespace home;
    const bool observe_only = argc == 4 && std::string_view(argv[3]) == "--observe-only";
    if (argc != 3 && !observe_only) {
        std::cerr << "Usage: ethertech-home-foundry <artifact-file> <expected-sha256> [--observe-only]\n";
        return 2;
    }
    std::string expected = argv[2];
    if (!guff::is_sha256(expected)) return fail("invalid expected digest");
    std::transform(expected.begin(), expected.end(), expected.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const std::filesystem::path artifact{argv[1]};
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
    request.payload = expected + "\n" + std::string(argv[1]);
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
    std::cout << "[GODSPEED] TASK_START | local artifact integrity check\n";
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

    std::cout << "[FORGE] FORGE_ACCEPTED | wall_ms=" << execution.wall_time_ms << '\n';
    std::cout << "[PROBE] ARTIFACT_MATCH | " << *actual << '\n';
    std::cout << "[HOME] HOME_COMMIT | canonical consequence accepted\n";
    std::cout << "[HAKUI] FRAME_READY | " << frame.bodies.size() << " body\n";
    std::cout << "[PROBE] STALE_REPLAY_REJECTED\n";
    std::cout << "[FORM] Semantic terminal projection; native city renderer pending\n";
    return 0;
}
