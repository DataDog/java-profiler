---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:58:29 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 53-64 cores)</summary>

```
1796846098 64
1796846103 64
1796846108 64
1796846113 64
1796846118 64
1796846123 58
1796846128 58
1796846133 58
1796846138 58
1796846143 58
1796846148 58
1796846153 58
1796846158 58
1796846163 58
1796846168 58
1796846173 58
1796846178 58
1796846183 53
1796846188 53
1796846193 53
```
</details>

---

