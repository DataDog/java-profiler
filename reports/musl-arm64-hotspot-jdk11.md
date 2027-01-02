---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2027-01-02 00:05:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 10 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (1 unique values: 25-25 cores)</summary>

```
1798866093 25
1798866098 25
1798866103 25
1798866108 25
1798866113 25
1798866118 25
1798866123 25
1798866128 25
1798866133 25
1798866138 25
1798866143 25
1798866148 25
1798866153 25
1798866158 25
1798866163 25
1798866168 25
1798866173 25
1798866178 25
1798866183 25
1798866188 25
```
</details>

---

