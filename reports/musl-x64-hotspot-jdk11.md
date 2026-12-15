---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 07:23:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 34 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 63-94 cores)</summary>

```
1797337139 85
1797337144 85
1797337149 85
1797337154 85
1797337159 94
1797337164 94
1797337169 94
1797337174 94
1797337179 94
1797337184 94
1797337189 85
1797337194 85
1797337199 85
1797337204 85
1797337209 63
1797337214 63
1797337219 63
1797337224 63
1797337229 63
1797337234 63
```
</details>

---

