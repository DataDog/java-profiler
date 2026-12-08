---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 13:50:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 9 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 61-65 cores)</summary>

```
1796755517 65
1796755522 65
1796755527 65
1796755532 65
1796755537 65
1796755542 65
1796755547 65
1796755553 65
1796755558 65
1796755563 63
1796755568 63
1796755573 63
1796755578 63
1796755583 63
1796755588 61
1796755593 61
1796755598 61
1796755603 61
1796755608 63
1796755613 63
```
</details>

---

