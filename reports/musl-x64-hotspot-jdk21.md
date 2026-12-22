---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 10:45:45 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 11 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 67-75 cores)</summary>

```
1797954038 67
1797954043 67
1797954048 67
1797954053 67
1797954059 67
1797954064 67
1797954069 67
1797954074 69
1797954079 69
1797954084 69
1797954089 69
1797954094 69
1797954099 69
1797954104 69
1797954109 69
1797954114 69
1797954119 69
1797954124 69
1797954129 69
1797954134 73
```
</details>

---

