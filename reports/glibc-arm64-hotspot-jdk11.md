---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 16:13:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 59 |
| Sample Rate | 0.98/sec |
| Health Score | 61% |
| Threads | 7 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 34-51 cores)</summary>

```
1796764106 34
1796764111 34
1796764116 49
1796764121 49
1796764126 49
1796764131 49
1796764136 49
1796764141 51
1796764146 51
1796764151 51
1796764156 51
1796764161 51
1796764166 51
1796764171 36
1796764176 36
1796764181 36
1796764186 36
1796764191 41
1796764196 41
1796764201 41
```
</details>

---

