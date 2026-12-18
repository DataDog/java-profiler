---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 11:22:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 9 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797610657 32
1797610662 32
1797610667 32
1797610672 32
1797610677 32
1797610682 32
1797610687 32
1797610692 32
1797610697 32
1797610702 32
1797610707 32
1797610712 32
1797610717 32
1797610722 32
1797610727 32
1797610732 32
1797610737 32
1797610742 32
1797610747 32
1797610752 32
```
</details>

---

