---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 04:34:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 8 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 36-54 cores)</summary>

```
1796895046 36
1796895051 36
1796895056 36
1796895061 36
1796895066 36
1796895071 36
1796895076 36
1796895081 49
1796895086 49
1796895091 49
1796895096 49
1796895101 49
1796895106 49
1796895111 49
1796895116 49
1796895121 49
1796895126 49
1796895131 54
1796895136 54
1796895141 54
```
</details>

---

