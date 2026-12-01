---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 11:45:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 78 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 11 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 78-86 cores)</summary>

```
1796143296 78
1796143301 78
1796143306 78
1796143311 81
1796143316 81
1796143321 81
1796143327 81
1796143332 81
1796143337 81
1796143342 81
1796143347 81
1796143352 81
1796143357 81
1796143362 81
1796143367 81
1796143372 81
1796143377 81
1796143382 81
1796143387 79
1796143392 79
```
</details>

---

