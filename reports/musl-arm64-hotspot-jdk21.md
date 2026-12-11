---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 11:26:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 57 |
| Sample Rate | 0.95/sec |
| Health Score | 59% |
| Threads | 9 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 29-61 cores)</summary>

```
1797006044 30
1797006049 30
1797006054 30
1797006059 29
1797006064 29
1797006069 29
1797006074 29
1797006079 29
1797006084 30
1797006089 30
1797006094 29
1797006099 29
1797006104 29
1797006109 29
1797006114 29
1797006119 29
1797006124 29
1797006129 29
1797006134 29
1797006139 29
```
</details>

---

