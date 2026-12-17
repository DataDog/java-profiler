---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 01:30:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 63-85 cores)</summary>

```
1797488832 85
1797488837 66
1797488842 66
1797488847 66
1797488852 66
1797488857 66
1797488862 66
1797488867 63
1797488872 63
1797488878 63
1797488883 63
1797488888 63
1797488893 63
1797488898 63
1797488903 63
1797488908 63
1797488913 63
1797488918 69
1797488923 69
1797488928 69
```
</details>

---

