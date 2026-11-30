---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-11-30 09:23:44 EST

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
| CPU Cores (start) | 19 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 8 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 14-48 cores)</summary>

```
1796048116 19
1796048121 19
1796048126 19
1796048131 19
1796048136 19
1796048141 19
1796048146 19
1796048151 19
1796048156 19
1796048161 14
1796048166 14
1796048171 14
1796048176 14
1796048181 14
1796048186 14
1796048191 14
1796048196 14
1796048201 14
1796048206 14
1796048211 14
```
</details>

---

