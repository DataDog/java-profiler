---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 11:43:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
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
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 13 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796920612 64
1796920617 64
1796920622 64
1796920627 64
1796920632 64
1796920637 64
1796920642 64
1796920647 64
1796920652 64
1796920657 64
1796920662 64
1796920667 64
1796920672 64
1796920677 64
1796920682 64
1796920687 64
1796920692 64
1796920697 64
1796920702 64
1796920707 64
```
</details>

---

