# esp-musicvisualizer Specification Guide

**Repository:** tobexyz/esp-musicvisualizer  
**Branch:** `spec/expanded-design-and-tasks`  
**Status:** Complete specification, ready for Phase 8 (board testing)

---

## 🎯 Quick Reference

### What Is This Project?

An **ESP32-based Sendspin visualizer** that displays real-time music data as animated RGB LEDs. It connects to a Sendspin server (like YAACC) over an encrypted WebSocket and renders spectrum, loudness, and beat data as light patterns perfectly synchronized with playback.

### Project Status

| Aspect | Status | Comment |
|--------|--------|---------|
| **Specification** | ✅ Complete | 1,650+ lines across 5 documents |
| **Code (Core)** | ✅ Complete | All 46 foundation tasks done |
| **Firmware** | ✅ Complete | Compiles for 3 boards |
| **Testing** | ✅ Complete | 150+ unit tests passing |
| **Real Server** | ✅ Validated | Interop with YAACC confirmed |
| **Hardware** | ⏳ In Progress | Phase 8: First board run (TBD) |

### Key Numbers

- **46 tasks complete** (foundation: phases 1-7)
- **60+ total tasks** (all phases: 1-9)
- **1,873 lines added** (this branch)
- **23 modules** (documented with responsibilities)
- **10+ API endpoints** (web UI specification)
- **3 FreeRTOS tasks** (concurrent processing)
- **9 development phases** (clear progression)

---

## 📚 Documentation Organization

```
.claude/specs/
│
├── QUICK-START.md ........................... ← START HERE (2 min)
│   • 2-minute architecture overview
│   • Navigation guide
│   • FAQ and cross-references
│
├── 2026-12-05-esp-musicvisualizer/
│   │
│   ├── requirements.md ....................... (Problem & Goals)
│   │   • 6 goals (G1-G6)
│   │   • Constraints and facts
│   │   • Acceptance criteria (A-E)
│   │
│   ├── design.md ............................ (How to Build It) ← EXPANDED
│   │   • System architecture (3 layers)
│   │   • 23 module responsibilities
│   │   • Protocol sequences + ASCII diagrams
│   │   • HTTP API specification
│   │   • Security & memory budgets
│   │
│   ├── tasks.md ............................ (What to Do) ← EXPANDED
│   │   • 60+ tasks in 9 phases
│   │   • Phase 1-7: Foundation (complete)
│   │   • Phase 8: Board testing (critical path)
│   │   • Phase 9: Post-MVP features
│   │
│   ├── decisions.md ......................... (Why These Choices)
│   │   • 12 key decisions (D1-D12)
│   │   • 6 open questions (O1-O6)
│   │
│   ├── GENERATION-SUMMARY.md ............... (This Generation)
│   │   • What changed from original
│   │   • How to use each document
│   │   • By-role guidance
│   │
│   └── wroom32.md .......................... (Hardware Reference)
│       • Classic ESP32 notes
│       • Pin considerations
```

---

## 🚀 Getting Started (Choose Your Path)

### Path 1: I'm New to the Project (1 hour)

```
1. QUICK-START.md (2 min)
   ↓ Understand what it does and get oriented
2. requirements.md (5 min)
   ↓ Learn what problem it solves
3. design.md (20 min)
   ↓ Understand the architecture
4. tasks.md scan (30 min)
   ↓ See what's been done and what's next
```

**Result:** Solid understanding of project scope and structure

### Path 2: I'm Implementing Something

```
1. design.md / Module Responsibilities
   ↓ Find your module's spec
2. tasks.md / Find your phase
   ↓ Get the exact task description
3. Task subtasks
   ↓ Use as PR checklist
4. Test section
   ↓ Know what to test
```

**Result:** Clear implementation requirements and test criteria

### Path 3: I'm Testing/QA

```
1. tasks.md / Phase 8 (Board Testing)
   ↓ 15 concrete test scenarios
2. Each task's "Tested against" section
   ↓ Understand test coverage
3. Acceptance criteria (A-E)
   ↓ Know what success looks like
4. design.md / Security section
   ↓ Understand attack surface
```

**Result:** Comprehensive test plan tied to requirements

### Path 4: I'm Managing the Project

```
1. QUICK-START.md (2 min)
   ↓ Get the overview
2. tasks.md / All phases
   ↓ Copy into Jira/Linear
3. tasks.md / Phase 8
   ↓ Assign owner + deadline
4. BRANCH-SUMMARY.md
   ↓ Merge instructions
```

**Result:** Tasks imported into tracking tool, Phase 8 owner assigned

---

## 📊 Specification Breakdown

### By Document

| Doc | Size | Use | Read Time |
|-----|------|-----|-----------|
| requirements.md | 4.6K | Goals & constraints | 5 min |
| design.md | 25K | Architecture & specs | 20 min |
| tasks.md | 26K | Task breakdown | 30 min scan |
| decisions.md | 3.9K | Rationale | 5 min |
| QUICK-START.md | 5.5K | Navigation | 2 min |
| GENERATION-SUMMARY.md | 9.3K | This generation | 10 min |
| BRANCH-SUMMARY.md | 8K | Branch info | 5 min |

**Total: 82.2K of specification (read all in ~1 hour)**

### By Phase

| Phase | Tasks | Status | Purpose |
|-------|-------|--------|---------|
| 1. Specification | 3 | ✅ | Foundation |
| 2. Protocol & Crypto | 11 | ✅ | Encryption & handshake |
| 3. Session Management | 3 | ✅ | Protocol lifecycle |
| 4. Picture Rendering | 7 | ✅ | Visual effects |
| 5. Testing Infrastructure | 5 | ✅ | Validation framework |
| 6. Build & CI | 3 | ✅ | Firmware compilation |
| 7. Arduino Glue | 15 | ✅ | Hardware integration |
| **8. Board Testing** | **15** | **⏳** | **Real hardware** |
| 9. Post-MVP Features | 8 | ❌ | Roadmap (future) |

**Total: 71 items (46 complete, 15 in progress, 8 future)**

### By Module

**Core Protocol (lib/sendspin_core/):**
- Hash (SHA-1/256, HMAC, HKDF)
- Curve25519 (X25519 key agreement)
- ChaCha20-Poly1305 (AEAD cipher)
- Base64/base64url (encoding)
- Noise KKpsk2 (encryption handshake)
- WebSocket (RFC 6455)
- JSON (strict parser/writer)
- Session (protocol lifecycle)
- Visualizer (frame handling)
- Clock (synchronization)
- Settings (validation)
- LEDs (picture rendering)

**Arduino Glue (src/):**
- Main (setup/loop)
- State (shared state + mutexes)
- Store (NVS flash)
- WiFi Manager (station/AP/portal)
- Web Server (HTTP + JSON API)
- Web Page (embedded UI)
- Sendspin Server (TCP listener)
- LED Output (60 fps task)

---

## ✅ Acceptance Criteria

### Code Acceptance (Requirements A-D)

✅ **A: Crypto Primitives**
- SHA-1, SHA-256, HMAC, HKDF tested against Python `hashlib`
- X25519 tested against Python `cryptography` and RFC 7748
- ChaCha20-Poly1305 tested against RFC 7539
- All test vectors passing

✅ **B: Session Management**
- Noise handshake works (initiator ↔ responder)
- Full session lifecycle (hello → activation → stream)
- All error cases handled
- Fake server tests passing

✅ **C: Real Server Interop**
- Tested against YAACC Sendspin server
- Handshake successful
- Activation working
- Spectrum data received and rendered
- **Status: PASSED 2026-12-05**

✅ **D: CI/Build**
- ESP32 DevKit compiles
- ESP32-S3 compiles
- ESP32-C3 compiles (required USB CDC fix)
- Firmware artifacts generated

### Hardware Acceptance (Requirement E)

⏳ **E: Board Testing** (Phase 8, in progress)
- Captive portal opens on iPhone/Android/Windows
- Web UI responsive and functional
- LED strip displays effects (spectrum, VU, pulse)
- Sendspin server synchronization works
- Firmware update via web UI succeeds
- Settings persist across reboot
- Factory reset (BOOT button) works
- Performance metrics captured (memory, latency, power)

---

## 🛠️ How Documents Support Different Roles

### Product Manager
**Use:**
- requirements.md (goals & constraints)
- tasks.md (all phases as tracking template)
- QUICK-START.md (status at a glance)

**Do:**
- Copy tasks into Jira/Linear
- Track completion percentage
- Monitor Phase 8 (critical path)

### Software Architect
**Use:**
- design.md (architecture & modules)
- decisions.md (tradeoffs explained)
- tasks.md (dependencies between phases)

**Do:**
- Review module responsibilities
- Validate protocol sequences
- Approve design before Phase 8

### Developer
**Use:**
- design.md (module specification)
- tasks.md (your specific phase)
- decisions.md (why things are this way)

**Do:**
- Implement assigned tasks
- Use subtasks as PR checklist
- Reference module specs during code review

### QA/Tester
**Use:**
- tasks.md / Phase 8 (test scenarios)
- design.md (edge cases & security)
- Each task's "Tested against" section

**Do:**
- Build test cases from Phase 8 tasks
- Track test coverage per module
- Validate against acceptance criteria

### DevOps/CI-CD
**Use:**
- tasks.md / Phase 6 (Build & CI)
- platformio.ini (build configuration)
- .github/workflows/ci.yml (automation)

**Do:**
- Monitor firmware compilation
- Track test results
- Manage firmware artifacts

### Tech Lead
**Use:**
- design.md (complete specification)
- decisions.md (design rationale)
- All documents (single source of truth)

**Do:**
- Review all PRs against design
- Approve deviations from spec
- Manage technical roadmap

---

## 🔄 Workflows

### Reviewing a PR

```
1. Check commit message
   ├─ References task ID from tasks.md
   └─ Explains why the change
2. Review code against design.md
   ├─ Module responsibilities
   ├─ Protocol sequences
   └─ Security considerations
3. Verify tests per tasks.md
   ├─ Task specifies "Tested against: X"
   └─ PR includes those tests
4. Approve if:
   ├─ Matches design
   ├─ Covers test cases
   └─ Passes all checks
```

### Tracking Progress

```
1. Copy tasks.md into project tracker
2. As PRs merge:
   ├─ Mark corresponding tasks complete
   ├─ Add burn-down chart
   └─ Track % completion
3. At milestone:
   ├─ Document lessons learned
   ├─ Update design.md if needed
   └─ Adjust Phase 9 roadmap
```

### Onboarding New Team Member

```
1. Day 1:
   ├─ Read QUICK-START.md (2 min)
   ├─ Read requirements.md (5 min)
   └─ Skim design.md (20 min)
2. Day 2:
   ├─ Read full design.md (read time: 20 min)
   ├─ Understand their module
   └─ Identify their Phase 8+ tasks
3. Day 3:
   ├─ Start work
   ├─ Use task subtasks as checklist
   └─ Reference design as needed
```

---

## 🚨 Common Questions

**Q: Where do I find what to implement next?**  
A: tasks.md / Phase 8 (board testing). Those 15 tasks are the critical path.

**Q: How do I know if my implementation is correct?**  
A: Check design.md / Module Responsibilities for your module. That's the spec.

**Q: What if I think the design is wrong?**  
A: Document it in a task comment. Discuss with tech lead. Update decisions.md if approved.

**Q: How do I update the spec after Phase 8?**  
A: Add findings to design.md. Update tasks.md with new subtasks. Keep in this branch or merge to main.

**Q: What about Phase 9 (post-MVP)?**  
A: Those are future. Track in separate branch or Jira epic. Use decisions.md O1-O6 as starting point.

**Q: Can I commit directly to main?**  
A: No. Create feature branch, make PR, link to task ID, get review, merge.

**Q: How often should we update the spec?**  
A: After each major phase completes. After real hardware findings. When making design decisions.

---

## 🎓 Key Concepts

### Three-Layer Architecture
1. **Core Protocol** (lib/sendspin_core/): Host-testable, no Arduino dependencies
2. **Arduino Glue** (src/): ESP32-specific, FreeRTOS tasks, hardware I/O
3. **Hardware**: ESP32 chip, WiFi, NeoPixel LEDs

### Nine Phases
1. **Specification**: Requirements and design
2. **Protocol**: Cryptography and handshake
3. **Session**: Client lifecycle management
4. **Rendering**: Visual effects and animations
5. **Testing**: Validation infrastructure
6. **Build**: Compilation and CI/CD
7. **Glue**: Hardware integration
8. **Board**: Real hardware testing (critical path)
9. **Future**: Post-MVP features

### Five Concurrency Domains
1. **Main Loop**: WiFi and web server
2. **Sendspin Task**: Protocol handshake and session
3. **LED Task**: 60 fps picture rendering
4. **FreeRTOS**: Task switching and synchronization
5. **Mutexes**: session_mutex, settings_mutex

---

## 📞 Support & Next Steps

### For Questions
1. Check the relevant document (see "Quick Reference" above)
2. Search QUICK-START.md FAQ
3. Consult design.md Module Responsibilities
4. Ask in team meeting

### For Next Phase
1. Create PR from this branch
2. Get team review
3. Merge to main
4. Copy tasks.md into project tracker
5. Assign Phase 8 owner
6. Begin board testing

### For Contributions
1. Find task in tasks.md
2. Create feature branch from spec/expanded-design-and-tasks
3. Work on task subtasks
4. Create PR with task ID in commit message
5. Link to design.md specs for review
6. Merge when approved

---

## 🏁 Conclusion

You now have:

✅ **Complete specification** (1,650+ lines)  
✅ **Clear task breakdown** (60+ items)  
✅ **Implementation guide** (design.md)  
✅ **Test plan** (Phase 8)  
✅ **Roadmap** (Phases 1-9)  

**Next: Team review and Phase 8 execution**

**Questions?** See QUICK-START.md or design.md / Module Responsibilities.
