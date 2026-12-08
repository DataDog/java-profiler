---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 05:58:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 83 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (2 unique values: 87-96 cores)</summary>

```
1796726959 87
1796726964 87
1796726969 87
1796726974 87
1796726979 87
1796726984 87
1796726989 87
1796726994 87
1796726999 87
1796727004 96
1796727009 96
1796727014 96
1796727019 96
1796727024 96
1796727029 96
1796727034 96
1796727039 96
1796727044 96
1796727049 96
1796727054 96
```
</details>

---

