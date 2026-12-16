---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 09:21:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 63-66 cores)</summary>

```
1797430585 66
1797430590 66
1797430596 66
1797430601 66
1797430606 66
1797430611 66
1797430616 66
1797430621 66
1797430626 63
1797430631 63
1797430636 63
1797430641 63
1797430646 63
1797430651 63
1797430656 63
1797430661 63
1797430666 63
1797430671 63
1797430676 63
1797430681 65
```
</details>

---

