---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 09:03:12 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 34-44 cores)</summary>

```
1796911079 39
1796911084 39
1796911089 39
1796911094 39
1796911099 39
1796911104 34
1796911109 34
1796911114 34
1796911119 34
1796911124 34
1796911129 34
1796911134 34
1796911139 34
1796911144 34
1796911149 34
1796911154 34
1796911159 34
1796911164 34
1796911169 39
1796911174 39
```
</details>

---

