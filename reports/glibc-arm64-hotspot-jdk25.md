---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 09:37:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 58-64 cores)</summary>

```
1796999620 62
1796999625 64
1796999630 64
1796999635 64
1796999640 64
1796999645 64
1796999650 64
1796999655 64
1796999660 64
1796999665 64
1796999670 64
1796999675 64
1796999680 64
1796999685 64
1796999690 64
1796999695 64
1796999700 64
1796999705 64
1796999710 64
1796999715 64
```
</details>

---

