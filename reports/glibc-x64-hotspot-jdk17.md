---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 07:16:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 58-76 cores)</summary>

```
1797941506 60
1797941511 60
1797941516 60
1797941521 60
1797941526 60
1797941531 60
1797941536 60
1797941541 60
1797941546 60
1797941551 60
1797941556 58
1797941561 58
1797941566 76
1797941571 76
1797941576 76
1797941581 76
1797941586 76
1797941591 76
1797941596 76
1797941601 65
```
</details>

---

