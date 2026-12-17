---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:53:31 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797483029 32
1797483034 32
1797483039 32
1797483044 32
1797483049 32
1797483054 32
1797483059 32
1797483064 32
1797483069 32
1797483074 32
1797483079 32
1797483084 32
1797483089 32
1797483094 32
1797483099 32
1797483104 32
1797483109 32
1797483114 32
1797483119 32
1797483124 32
```
</details>

---

