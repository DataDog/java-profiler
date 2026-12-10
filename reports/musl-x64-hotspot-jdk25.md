---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 09:03:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 48-68 cores)</summary>

```
1796911078 48
1796911083 48
1796911088 48
1796911093 68
1796911098 68
1796911103 68
1796911108 68
1796911113 68
1796911118 68
1796911123 68
1796911128 68
1796911133 68
1796911138 68
1796911143 68
1796911148 68
1796911153 68
1796911158 68
1796911163 68
1796911168 68
1796911173 68
```
</details>

---

