---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 10:41:56 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 13 |
| Allocations | 31 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796917108 30
1796917113 30
1796917118 30
1796917123 30
1796917128 30
1796917133 30
1796917138 30
1796917143 30
1796917148 30
1796917153 30
1796917158 30
1796917163 30
1796917168 25
1796917173 25
1796917178 25
1796917183 25
1796917188 25
1796917193 25
1796917198 25
1796917203 25
```
</details>

---

