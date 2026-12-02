---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 16:13:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796245598 64
1796245603 64
1796245608 64
1796245613 64
1796245618 64
1796245623 64
1796245628 64
1796245633 64
1796245638 64
1796245643 64
1796245648 64
1796245653 64
1796245658 64
1796245663 64
1796245668 64
1796245673 64
1796245678 64
1796245683 64
1796245688 64
1796245693 64
```
</details>

---

