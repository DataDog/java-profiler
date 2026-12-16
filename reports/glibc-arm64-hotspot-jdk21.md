---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 07:24:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 91 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1797423665 46
1797423670 46
1797423675 46
1797423680 46
1797423685 46
1797423690 41
1797423695 41
1797423700 41
1797423705 41
1797423710 41
1797423715 41
1797423720 41
1797423725 41
1797423730 41
1797423735 41
1797423740 41
1797423745 41
1797423750 41
1797423755 41
1797423760 46
```
</details>

---

