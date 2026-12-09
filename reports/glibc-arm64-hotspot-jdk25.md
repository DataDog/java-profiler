---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 12:26:51 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 7 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 42-64 cores)</summary>

```
1796836986 47
1796836991 47
1796836996 47
1796837001 47
1796837006 47
1796837011 47
1796837016 47
1796837021 47
1796837026 42
1796837031 42
1796837036 42
1796837041 42
1796837046 42
1796837051 42
1796837057 42
1796837062 42
1796837067 59
1796837072 59
1796837077 59
1796837082 59
```
</details>

---

