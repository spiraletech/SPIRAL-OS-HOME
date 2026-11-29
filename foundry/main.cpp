#include "home/guff_home_cartridge.hpp"
#include "home/hakui_adapter.hpp"
#include "guff/sha256.hpp"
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
    if (argc != 3) {
        std::cerr << "Usage: ethertech-home-foundry <artifact-file> <expected-sha256>\n";
        return 2;
    }
    std::string expected = argv[2];
    if (!guff::is_sha256(expected)) return fail("invalid expected digest");
    std::transform(expected.begin(), expected.end(), expected.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const std::filesystem::path artifact{argv[1]};
    std::error_code ec;
    if (!std::filesystem::is_regular_file(artifact, ec) || ec)
        return fail("artifact is not a readable regular file");

    std::cout << "[GODSPEED] TASK_START | local artifact integrity check\n";
    const auto actual = guff::sha256_file(artifact);
    if (!actual || *actual != expected) return fail("artifact digest mismatch or read failure");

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

    std::cout << "[PROBE] ARTIFACT_MATCH | " << *actual << '\n';
    std::cout << "[HOME] HOME_COMMIT | canonical consequence accepted\n";
    std::cout << "[HAKUI] FRAME_READY | " << frame.bodies.size() << " body\n";
    std::cout << "[PROBE] STALE_REPLAY_REJECTED\n";
    std::cout << "[FORM] Semantic terminal projection; native city renderer pending\n";
    return 0;
}
