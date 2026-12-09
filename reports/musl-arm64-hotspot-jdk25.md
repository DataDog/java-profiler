---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:43:22 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 8 |
| Allocations | 41 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 11 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (4 unique values: 32-64 cores)</summary>

```
1796827063 32
1796827068 32
1796827073 39
1796827078 39
1796827083 39
1796827088 39
1796827093 39
1796827098 39
1796827103 39
1796827108 59
1796827113 59
1796827118 59
1796827123 59
1796827128 59
1796827133 59
1796827138 59
1796827143 59
1796827148 59
1796827153 59
1796827158 59
```
</details>

---

