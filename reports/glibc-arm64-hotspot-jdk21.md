---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 11:25:04 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 50 |
| Sample Rate | 0.83/sec |
| Health Score | 52% |
| Threads | 8 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (5 unique values: 29-59 cores)</summary>

```
1796833141 34
1796833146 34
1796833151 34
1796833156 34
1796833161 34
1796833166 34
1796833171 34
1796833176 33
1796833181 33
1796833186 33
1796833191 33
1796833196 33
1796833201 33
1796833206 34
1796833211 34
1796833216 30
1796833221 30
1796833226 30
1796833231 30
1796833236 29
```
</details>

---

