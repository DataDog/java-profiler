---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 10:56:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 11 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 35-46 cores)</summary>

```
1796917705 46
1796917710 46
1796917715 46
1796917720 46
1796917725 46
1796917730 46
1796917735 46
1796917740 41
1796917745 41
1796917750 41
1796917755 41
1796917760 41
1796917765 41
1796917770 41
1796917775 41
1796917780 41
1796917785 41
1796917790 41
1796917795 41
1796917800 41
```
</details>

---

